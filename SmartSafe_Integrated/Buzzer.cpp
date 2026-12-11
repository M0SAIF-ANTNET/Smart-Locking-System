#include "Buzzer.h"
#include "PinConfig.h"
#include <esp_arduino_version.h>

static const int CH = 2;
static void toneWrite(uint32_t hz) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWriteTone(Pin::BUZZER, hz);
#else
  ledcWriteTone(CH, hz);
#endif
}

static const BeepStep P_BOOT[] = {{1000,80},{0,40},{1500,80},{0,40},{2000,120}};
static const BeepStep P_PRESS[] = {{2000,25}};
static const BeepStep P_PIN_OK[] = {{1800,70},{0,30},{2400,90}};
static const BeepStep P_AUTH_OK[] = {{1500,90},{0,30},{2000,90},{0,30},{2600,200}};
static const BeepStep P_AUTH_FAIL[] = {{400,250},{0,80},{300,350}};
static const BeepStep P_LOCKOUT[] = {{500,150},{0,100},{500,150},{0,100},{500,500}};
static const BeepStep P_TAMPER[] = {{2800,150},{0,100},{1800,150},{0,100},{2800,150},{0,300}};
static const BeepStep P_FAULT[] = {{2500,100},{0,100},{2500,100},{0,400}};
static const BeepStep P_LOCKED[] = {{1200,60},{800,100}};

#define PICK(x) { s_ = x; n_ = sizeof(x) / sizeof(BeepStep); break; }

void Buzzer::begin() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ok_ = ledcAttachChannel(Pin::BUZZER, 2000, 8, CH);
#else
  ok_ = ledcSetup(CH, 2000, 8) > 0;
  if (ok_) ledcAttachPin(Pin::BUZZER, CH);
#endif
  if (ok_) toneWrite(0);
}

void Buzzer::startStep(uint32_t now) {
  if (ok_) toneWrite(s_[i_].f);
  end_ = now + s_[i_].ms;
}

void Buzzer::play(Beep b, bool loop) {
  if (!ok_) return;
  if (playing_ && loop_ && !loop) return;
  switch (b) {
    case Beep::BOOT: PICK(P_BOOT)
    case Beep::PRESS: PICK(P_PRESS)
    case Beep::PIN_OK: PICK(P_PIN_OK)
    case Beep::AUTH_OK: PICK(P_AUTH_OK)
    case Beep::AUTH_FAIL: PICK(P_AUTH_FAIL)
    case Beep::LOCKOUT: PICK(P_LOCKOUT)
    case Beep::TAMPER: PICK(P_TAMPER)
    case Beep::SENSOR_FAULT: PICK(P_FAULT)
    case Beep::LOCKED: PICK(P_LOCKED)
  }
  i_ = 0;
  loop_ = loop;
  playing_ = true;
  startStep(millis());
}

void Buzzer::stop() {
  playing_ = false;
  loop_ = false;
  if (ok_) toneWrite(0);
}

void Buzzer::update(uint32_t now) {
  if (!playing_ || (int32_t)(now - end_) < 0) return;
  if (++i_ >= n_) {
    if (loop_) i_ = 0;
    else { stop(); return; }
  }
  startStep(now);
}
