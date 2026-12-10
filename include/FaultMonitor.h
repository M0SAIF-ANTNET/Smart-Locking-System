#pragma once
#include <Arduino.h>

class FaultMonitor {
public:
  void begin();
  void update(uint32_t now, bool adcFault);
  bool mpuOk() const { return mpuOk_; }
  bool oledOk() const { return oledOk_; }
  bool adcFault() const { return adc_; }
  bool critical() const { return !mpuOk_ || !oledOk_ || adc_; }
  const char* text() const;
private:
  static bool probe(uint8_t addr);
  bool mpuOk_ = true, oledOk_ = true, adc_ = false;
  uint8_t mpuFail_ = 0, oledFail_ = 0;
  uint32_t last_ = 0, lastRecover_ = 0;
};
