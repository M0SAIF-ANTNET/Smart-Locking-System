#include "ServoCtl.h"
#include "Config.h"
#include "PinConfig.h"
#include <esp_arduino_version.h>
static constexpr uint8_t CH = 0, RES = 14;

void ServoCtl::begin() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ok_ = ledcAttachChannel(Pin::SERVO, 50, RES, CH);
#else
  ok_ = ledcSetup(CH, 50, RES) > 0;
  if (ok_) ledcAttachPin(Pin::SERVO, CH);
#endif
  lockNow();
}
void ServoCtl::write(int a) {
  if (!ok_ || a == last_) return;
  a = constrain(a, SERVO_LOCKED, SERVO_UNLOCKED);
  uint32_t us = SERVO_LOCK_US +
    (uint32_t)a * (SERVO_UNLOCK_US - SERVO_LOCK_US) / (SERVO_UNLOCKED - SERVO_LOCKED);
  uint32_t duty = (us * (1UL << RES) + 10000UL) / 20000UL;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  if (!ledcWrite(Pin::SERVO, duty)) { ok_ = false; return; }
#else
  ledcWrite(CH, duty);
#endif
  last_ = a;
}
void ServoCtl::unlock() { if (ok_) target_ = SERVO_UNLOCKED; }
void ServoCtl::lockNow() {
  target_ = SERVO_LOCKED;
  cur_ = SERVO_LOCKED;
  write(cur_);
}
void ServoCtl::restoreUnlocked() {
  if (!ok_) return;
  target_ = cur_ = SERVO_UNLOCKED;
  write(cur_);
}
void ServoCtl::update(uint32_t now) {
  if (cur_ != target_ && now - t_ >= SERVO_STEP_MS) {
    t_ = now;
    cur_ += (target_ > cur_) ? 1 : -1;
    write(cur_);
  }
}
