#include "ServoCtl.h"
#include "Config.h"
#include "PinConfig.h"

static const int CH = 0;

void ServoCtl::begin() {
  ledcSetup(CH, 50, 16);
  ledcAttachPin(Pin::SERVO, CH);
}

void ServoCtl::write(int a) {
  if (a == last_) return;
  last_ = a;
  uint32_t us = 544 + (uint32_t)a * (2400 - 544) / 180;
  ledcWrite(CH, (uint32_t)((uint64_t)us * 65535 / 20000));
}

void ServoCtl::unlock() { target_ = SERVO_UNLOCKED; }

void ServoCtl::lockNow() {
  target_ = SERVO_LOCKED;
  cur_ = SERVO_LOCKED;
  write(SERVO_LOCKED);
}

void ServoCtl::update(uint32_t now) {
  if (cur_ != target_ && now - t_ >= SERVO_STEP_MS) {
    t_ = now;
    cur_ += (target_ > cur_) ? 1 : -1;
    write(cur_);
  }
}

void ServoCtl::restoreUnlocked() {
  target_ = SERVO_UNLOCKED;
  cur_ = SERVO_UNLOCKED;
  write(SERVO_UNLOCKED);
}
