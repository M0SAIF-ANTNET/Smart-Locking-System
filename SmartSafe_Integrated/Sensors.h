#pragma once
#include <Arduino.h>
#include "Config.h"

class Sensors {
public:
  void begin();
  bool initMpu();
  void update(uint32_t now, bool mpuPresent);
  int ldr() const { return avg_; }
  int rawLdr() const { return raw_; }
  bool adcFault() const { return adcFault_; }
  bool rawRailBad() const { return raw_ < ADC_FAULT_LOW || raw_ > ADC_FAULT_HIGH; }
  bool envActive() const { return env_; }
  uint32_t envStableFor(uint32_t now) const { return env_ ? now - envSince_ : 0; }
  bool tilt() const { return tilt_; }
  bool motion() const { return motion_; }
  bool shock() const { return shock_; }
  bool tiltPending() const { return tiltRaw_; }
  bool tamper() const { return tilt_ || motion_ || shock_; }
  bool mpuHealthy() const { return mpuHealthy_; }
  bool refReady() const { return refReady_; }
  uint8_t identity() const { return identity_; }
  float accelG() const { return g_; }
  float angleDeg() const { return angle_; }
  uint32_t adcLastGood() const { return adcLastGood_; }
  uint32_t mpuLastGood() const { return mpuLastGood_; }
private:
  bool writeReg(uint8_t reg, uint8_t value);
  bool readRegs(uint8_t reg, uint8_t* buf, size_t len);
  bool readMpu(uint32_t now);
  int buf_[ADC_AVG] = {};
  uint8_t idx_ = 0, adcBad_ = 0, hits_ = 0, refCount_ = 0, identity_ = 0;
  int avg_ = 0, raw_ = 0;
  bool adcFault_ = false, env_ = false, tilt_ = false, tiltRaw_ = false, motion_ = false, shock_ = false;
  bool configured_ = false, mpuHealthy_ = false, refReady_ = false;
  float rx_ = 0, ry_ = 0, rz_ = 0, g_ = 0, angle_ = 0;
  uint32_t lastAdc_ = 0, lastMpu_ = 0, lastMotion_ = 0, envSince_ = 0, tiltChange_ = 0;
  uint32_t bootAt_ = 0, lastInit_ = 0, readyAt_ = 0, adcLastGood_ = 0, mpuLastGood_ = 0;
};
