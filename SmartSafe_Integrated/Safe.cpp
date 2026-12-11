#include "Safe.h"

static const char* const NAMES[] = {
  "BOOT", "INITIALIZING", "LOCKED", "PIN_ENTRY", "AUTHENTICATION_PENDING",
  "ENVIRONMENT_VERIFICATION", "UNLOCKED", "TAMPER_ALARM", "LOCKOUT",
  "SENSOR_FAULT", "NETWORK_DEGRADED"
};

void Safe::go(State s, uint32_t now) {
  state_ = s; since_ = now;
  Serial.printf("STATE %s at %lu ms\n", NAMES[(int)s], (unsigned long)now);
}
bool Safe::critical() const {
  return f_.critical() || !st_.healthy() || !sv_.healthy() || !bz_.healthy();
}
const char* Safe::faultText() const {
  if (!sv_.healthy()) return "SERVO PWM FAULT";
  if (!bz_.healthy()) return "BUZZER PWM FAULT";
  if (!st_.healthy()) return "STORAGE FAULT";
  return f_.text();
}

void Safe::begin(uint32_t now) {
  armAt_ = now + ARM_DELAY_MS;
  netUp_ = now;
  // Begin physically locked, regardless of remembered state. Only restore after health checks.
  sv_.lockNow();
  if (st_.alarm() || st_.failed() >= MAX_FAILED) {
    startAlarm(now, "ALARM_RESTORED", "RESTORED");
  } else {
    bz_.play(Beep::BOOT);
    go(State::INITIALIZING, now);
  }
}

bool Safe::sensorsClear() const {
  return !critical() && !s_.tamper() && !s_.rawRailBad() &&
         !s_.tiltPending() && s_.refReady();
}

void Safe::finishStartup(uint32_t now) {
  if (!sensorsClear()) return;
  if (st_.alarm() || st_.failed() >= MAX_FAILED) {
    startAlarm(now, "ALARM_RESTORED", "RESTORED");
  } else if (st_.unlocked()) {
    sv_.restoreUnlocked();
    if (!sv_.healthy()) { enterFault(now); return; }
    method_ = "RESTORED";
    event_ = RECOVERY_EVENT;
    recoverySent_ = false;
    bz_.play(Beep::PIN_OK);
    go(State::UNLOCKED, now);
  } else {
    sv_.lockNow();
    go(State::LOCKED, now);
  }
}

void Safe::setMsg(const char* m, uint32_t now) {
  strncpy(msg_, m, sizeof(msg_) - 1);
  msg_[sizeof(msg_) - 1] = 0;
  msgUntil_ = now + MSG_MS;
}

void Safe::clearPin() {
  memset(pin_, 0, sizeof(pin_));
  pinLen_ = 0;
}

void Safe::addDigit(int k, uint32_t now) {
  if (pinLen_ < PIN_LEN) pin_[pinLen_++] = '1' + k;
  lastInput_ = now;
}

void Safe::startAlarm(uint32_t now, const char* event, const char* why) {
  sv_.lockNow(); // Fail-secure command precedes NVS or other work.
  clearPin();
  // Commit the alarm FIRST: if interrupted, alarm takes priority over remembered unlock.
  st_.setAlarm(true);
  st_.setUnlocked(false);
  alarmEnd_ = now + ALARM_MS;
  event_ = event;
  why_ = why;
  bz_.stop();
  bz_.play(Beep::TAMPER, true);
  Serial.printf("ALARM %s | LOCK command | duration=%lu ms\n",event_,(unsigned long)ALARM_MS);
  go(State::TAMPER_ALARM, now);
}

void Safe::enterFault(uint32_t now) {
  sv_.lockNow();
  uint32_t lastGood = f_.adcFault() ? s_.adcLastGood() :
    (!f_.mpuOk() ? s_.mpuLastGood() : (!f_.oledOk() ? f_.oledLastGood() : 0));
  uint32_t lockAt = millis();
  Serial.printf("FAULT %s | LOCK command t=%lu ms", faultText(), (unsigned long)lockAt);
  if (lastGood) Serial.printf(" | last-good gap=%lu ms", (unsigned long)(lockAt-lastGood));
  Serial.println();
  if (f_.critical()) startAlarm(now, "ALARM_WIRE_CUT", f_.text());
  else startAlarm(now, "ALARM_SYSTEM_FAULT", faultText());
}

void Safe::update(uint32_t now) {
  if (state_ == State::BOOT) return;
  // Fault/tamper preempts authentication and restoration, INCLUDING during startup.
  if (state_ != State::TAMPER_ALARM) {
    if (critical()) enterFault(now);
    else if (s_.shock()) startAlarm(now, "ALARM_SHOCK", "SHOCK");
    else if (s_.tilt()) startAlarm(now, "ALARM_TILT", "TILT");
    else if (s_.motion()) startAlarm(now, "ALARM_MOTION", "MOTION");
  }

  if (state_ == State::INITIALIZING) {
    while (b_.pressed() >= 0) {}
    if ((int32_t)(now-armAt_) >= 0) finishStartup(now);
    return;
  }
  // Keep recovery event until it has actually been sent, then show it for 60 s.
  if (strcmp(event_, RECOVERY_EVENT) == 0) {
    if (!recoverySent_ && n_.restoredEventPublished()) {
      recoverySent_ = true;
      recoverySentAt_ = now;
    }
    if (recoverySent_ && now - recoverySentAt_ >= RECOVERY_EVENT_MS) event_ = "NONE";
  }

  if (n_.online()) netUp_ = now;

  bool takesInput = state_ == State::LOCKED || state_ == State::NETWORK_DEGRADED ||
                    state_ == State::PIN_ENTRY || state_ == State::UNLOCKED;
  if (!takesInput) while (b_.pressed() >= 0) {}

  switch (state_) {
    case State::LOCKED:
    case State::NETWORK_DEGRADED: {
      int k = b_.pressed();
      if (k >= 0) {
        bz_.play(Beep::PRESS);
        clearPin();
        addDigit(k, now);
        go(State::PIN_ENTRY, now);
      } else if (state_ == State::LOCKED && now - netUp_ > NET_DEGRADED_MS) {
        go(State::NETWORK_DEGRADED, now);
      } else if (state_ == State::NETWORK_DEGRADED && now - netUp_ <= NET_DEGRADED_MS) {
        go(State::LOCKED, now);
      }
      break;
    }

    case State::PIN_ENTRY: {
      int k = b_.pressed();
      if (k >= 0) {
        bz_.play(Beep::PRESS);
        addDigit(k, now);
        if (pinLen_ >= PIN_LEN) go(State::AUTHENTICATION_PENDING, now);
      } else if (now - lastInput_ > PIN_TIMEOUT_MS) {
        clearPin();
        go(State::LOCKED, now);
      }
      break;
    }

    case State::AUTHENTICATION_PENDING:
      if (now - since_ >= AUTH_PENDING_MS) {
        bool ok = strncmp(pin_, SAFE_PIN, PIN_LEN) == 0;
        clearPin();
        if (ok) {
          bz_.play(Beep::PIN_OK);
          // Require a NEW environmental action after PIN verification.
          envReady_ = !s_.envActive();
          go(State::ENVIRONMENT_VERIFICATION, now);
        } else {
          uint8_t f = st_.failed() < MAX_FAILED ? st_.failed() + 1 : MAX_FAILED;
          st_.setFailed(f);
          if (!st_.healthy()) { enterFault(now); break; }
          bz_.play(Beep::AUTH_FAIL);
          if (f >= MAX_FAILED) {
            startAlarm(now, "ALARM_3_WRONG_PINS", "3 WRONG PINS");
          } else {
            setMsg("WRONG PIN", now);
            go(State::LOCKED, now);
          }
        }
      }
      break;

    case State::ENVIRONMENT_VERIFICATION:
      if (!s_.envActive() && !s_.rawRailBad()) envReady_ = true;
      if (envReady_ && !s_.rawRailBad() && s_.refReady() &&
          s_.envStableFor(now) >= ENV_STABLE_MS && sensorsClear()) {
        st_.setFailed(0);
        st_.setUnlocked(true);
        if (!st_.healthy()) { enterFault(now); break; }
        sv_.unlock();
        method_ = "MULTI_FACTOR";
        bz_.play(Beep::AUTH_OK);
        go(State::UNLOCKED, now);
      } else if (now - since_ > ENV_TIMEOUT_MS) {
        setMsg("ENV TIMEOUT", now);
        bz_.play(Beep::AUTH_FAIL);
        go(State::LOCKED, now);
      }
      break;

    case State::UNLOCKED:
      if (b_.pressed() >= 0 || now - since_ >= UNLOCK_HOLD_MS) {
        // Persist LOCKED before the normal ramp; storage failure locks immediately.
        st_.setUnlocked(false);
        if (!st_.healthy()) { enterFault(now); break; }
        sv_.lock();
        bz_.play(Beep::LOCKED);
        go(State::LOCKED, now);
      }
      break;

    case State::TAMPER_ALARM:
      // No button can cancel the alarm. Extend it if the hardware is still unsafe.
      if ((int32_t)(now-alarmEnd_) >= 0) {
        if (!sensorsClear()) {
          alarmEnd_ = now + ALARM_MS;
        } else {
          st_.setUnlocked(false);
          st_.setFailed(0);
          if (st_.healthy()) st_.setAlarm(false);
          if (!st_.healthy()) { alarmEnd_ = now + ALARM_MS; break; }
          bz_.stop();
          event_ = "NONE";
          method_ = "NONE";
          go(State::LOCKED, now);
        }
      }
      break;

    default:
      break;
  }
}

Telemetry Safe::telemetry(uint32_t now) const {
  Telemetry t = {};
  bool alarm = state_ == State::TAMPER_ALARM;
  t.safeState = state_ == State::UNLOCKED ? "UNLOCKED" : (alarm ? "TAMPER_ALARM" : "LOCKED");
  t.fsmState = NAMES[(int)state_];
  t.unlockMethod = method_;
  t.event = event_;
  t.tamper = alarm;
  t.failed = st_.failed();
  t.ambient = s_.ldr();
  t.servo = sv_.angle();
  t.mpuOk = f_.mpuOk();
  t.oledOk = f_.oledOk();
  t.tilt = s_.tilt();
  t.adcFault = f_.adcFault();
  t.uptime = now;
  return t;
}

DisplayInfo Safe::displayInfo(uint32_t now) const {
  DisplayInfo d = {};
  d.failed = st_.failed();
  d.ldr = s_.ldr();
  d.wifi = n_.wifiUp();
  d.mqtt = n_.mqttUp();
  d.pinLen = pinLen_;
  const char* det = "";
  switch (state_) {
    case State::LOCKED: d.title = "LOCKED"; det = "ENTER PIN"; break;
    case State::NETWORK_DEGRADED: d.title = "LOCKED"; det = "NO NETWORK"; break;
    case State::PIN_ENTRY: d.title = "PIN"; d.showPin = true; det = "ENTER PIN"; break;
    case State::AUTHENTICATION_PENDING: d.title = "CHECKING"; d.showPin = true; det = "VERIFYING PIN"; break;
    case State::ENVIRONMENT_VERIFICATION: d.title = "LIGHT"; det = envReady_ ? "COVER LDR 1s" : "UNCOVER LDR FIRST"; break;
    case State::UNLOCKED: d.title = "UNLOCKED"; det = strcmp(event_, RECOVERY_EVENT) == 0 ? "RESTORED | BTN LOCK" : "PRESS ANY = LOCK"; break;
    case State::TAMPER_ALARM: d.title = "TAMPER!"; break;
    default: d.title = "BOOT"; det = "STARTING"; break;
  }
  if (state_ == State::TAMPER_ALARM) {
    uint32_t left = (int32_t)(alarmEnd_-now)>0 ? (alarmEnd_-now+999)/1000 : 0;
    snprintf(d.detail, sizeof(d.detail), "%s %lus", why_, (unsigned long)left);
  } else if ((int32_t)(msgUntil_-now)>0 && state_ == State::LOCKED) {
    strncpy(d.detail, msg_, sizeof(d.detail) - 1);
  } else {
    strncpy(d.detail, det, sizeof(d.detail) - 1);
  }
  return d;
}
