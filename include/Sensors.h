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
  uint32_t envStableFor(uint32_t now) const { return env_ ? now - envSince_ : 0; }
  bool tilt() const { return tilt_; }
  bool shock() const { return shock_; }
  bool tamper() const { return shock_ || (TILT_TRIGGERS_ALARM && tilt_); }
private:
  bool readMpu();
  int buf_[ADC_AVG] = {};
  uint8_t idx_ = 0, adcBad_ = 0;
  int avg_ = 0, raw_ = 0;
  bool adcFault_ = false, env_ = false, tilt_ = false, tiltRaw_ = false, shock_ = false;
  uint32_t lastAdc_ = 0, lastMpu_ = 0, envSince_ = 0, tiltChange_ = 0;
};
