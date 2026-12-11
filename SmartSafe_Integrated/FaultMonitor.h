#pragma once
#include <Arduino.h>

class FaultMonitor {
public:
  void begin(bool mpuHealthy);
  void update(uint32_t now, bool adcFault, bool mpuHealthy);
  void oledFailure() { oledOk_ = false; oledFail_ = 1; }
  bool mpuPresent() const { return mpuPresent_; }
  bool mpuOk() const { return mpuPresent_ && mpuHealthy_; }
  bool oledOk() const { return oledOk_; }
  bool adcFault() const { return adc_; }
  bool critical() const { return !mpuOk() || !oledOk() || adc_; }
  const char* text() const;
  uint32_t mpuLastGood() const { return mpuLastGood_; }
  uint32_t oledLastGood() const { return oledLastGood_; }
private:
  static bool probe(uint8_t addr);
  bool mpuPresent_ = false, mpuHealthy_ = false, oledOk_ = false, adc_ = false;
  uint8_t mpuFail_ = 0, oledFail_ = 0;
  uint32_t last_ = 0, mpuLastGood_ = 0, oledLastGood_ = 0;
};
