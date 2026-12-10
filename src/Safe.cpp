#include "Safe.h"

static const char* const NAMES[] = {
  "BOOT", "INITIALIZING", "LOCKED", "PIN_ENTRY", "AUTHENTICATION_PENDING",
  "ENVIRONMENT_VERIFICATION", "UNLOCKED", "TAMPER_ALARM", "LOCKOUT",
  "SENSOR_FAULT", "NETWORK_DEGRADED"
};

void Safe::begin(uint32_t now) {
  armAt_ = now + ARM_DELAY_MS;
  netUp_ = now;
  bz_.play(Beep::BOOT);
  go(State::INITIALIZING, now);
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

void Safe::startLockout(uint32_t now) {
  clearPin();
  sv_.lock();
  st_.setLockout(true);
  lockoutEnd_ = now + LOCKOUT_MS;
  bz_.stop();
  bz_.play(Beep::LOCKOUT);
  go(State::LOCKOUT, now);
}

void Safe::enterIdle(uint32_t now) {
  if (st_.lockout()) startLockout(now);
  else go(State::LOCKED, now);
}

void Safe::enterTamper(uint32_t now) {
  clearPin();
  sv_.lockNow();
  st_.setLockout(true);
  bz_.stop();
  bz_.play(Beep::TAMPER, true);
  clearing_ = false;
  go(State::TAMPER_ALARM, now);
}

void Safe::enterFault(uint32_t now) {
  clearPin();
  sv_.lockNow();
  bz_.stop();
  bz_.play(Beep::SENSOR_FAULT, true);
  clearing_ = false;
  go(State::SENSOR_FAULT, now);
}

void Safe::update(uint32_t now) {
  if (state_ == State::BOOT) return;
  if (state_ == State::INITIALIZING) {
    if (now >= armAt_) enterIdle(now);
    return;
  }

  if (state_ != State::TAMPER_ALARM) {
    if (s_.tamper()) enterTamper(now);
    else if (state_ != State::SENSOR_FAULT && f_.critical()) enterFault(now);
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
          go(State::ENVIRONMENT_VERIFICATION, now);
        } else {
          uint8_t f = st_.failed() + 1;
          st_.setFailed(f);
          bz_.play(Beep::AUTH_FAIL);
          if (f >= MAX_FAILED) {
            startLockout(now);
          } else {
            setMsg("WRONG PIN", now);
            go(State::LOCKED, now);
          }
        }
      }
      break;

    case State::ENVIRONMENT_VERIFICATION:
      if (s_.envStableFor(now) >= ENV_STABLE_MS) {
        sv_.unlock();
        st_.setFailed(0);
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
        sv_.lock();
        bz_.play(Beep::LOCKED);
        go(State::LOCKED, now);
      }
      break;

    case State::LOCKOUT:
      if (now >= lockoutEnd_) {
        st_.setLockout(false);
        st_.setFailed(0);
        go(State::LOCKED, now);
      }
      break;

    case State::TAMPER_ALARM:
      if (s_.tamper()) {
        clearing_ = false;
      } else {
        if (!clearing_) { clearing_ = true; clearSince_ = now; }
        if (now - clearSince_ >= TAMPER_CLEAR_MS) {
          bz_.stop();
          if (f_.critical()) enterFault(now);
          else startLockout(now);
        }
      }
      break;

    case State::SENSOR_FAULT:
      if (f_.critical()) {
        clearing_ = false;
      } else {
        if (!clearing_) { clearing_ = true; clearSince_ = now; }
        if (now - clearSince_ >= FAULT_CLEAR_MS) {
          bz_.stop();
          enterIdle(now);
        }
      }
      break;

    default:
      break;
  }
}

Telemetry Safe::telemetry(uint32_t now) const {
  Telemetry t = {};
  bool alarm = state_ == State::TAMPER_ALARM || state_ == State::SENSOR_FAULT;
  t.safeState = state_ == State::UNLOCKED ? "UNLOCKED" : (alarm ? "TAMPER_ALARM" : "LOCKED");
  t.fsmState = NAMES[(int)state_];
  t.unlockMethod = method_;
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
    case State::ENVIRONMENT_VERIFICATION: d.title = "LIGHT"; det = "HOLD LIGHT LEVEL"; break;
    case State::UNLOCKED: d.title = "UNLOCKED"; det = "PRESS ANY = LOCK"; break;
    case State::TAMPER_ALARM: d.title = "TAMPER!"; det = "SECURED"; break;
    case State::LOCKOUT: d.title = "LOCKOUT"; break;
    case State::SENSOR_FAULT: d.title = "FAULT"; det = f_.text(); break;
    default: d.title = "BOOT"; det = "STARTING"; break;
  }
  if (state_ == State::LOCKOUT) {
    uint32_t left = lockoutEnd_ > now ? (lockoutEnd_ - now + 999) / 1000 : 0;
    snprintf(d.detail, sizeof(d.detail), "WAIT %lus", (unsigned long)left);
  } else if (now < msgUntil_ && state_ == State::LOCKED) {
    strncpy(d.detail, msg_, sizeof(d.detail) - 1);
  } else {
    strncpy(d.detail, det, sizeof(d.detail) - 1);
  }
  return d;
}
