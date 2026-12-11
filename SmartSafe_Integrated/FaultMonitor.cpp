#include "FaultMonitor.h"
#include "Config.h"
#include <Wire.h>

bool FaultMonitor::probe(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}
void FaultMonitor::begin(bool mpuHealthy) {
  mpuHealthy_ = mpuHealthy;
  mpuPresent_ = probe(MPU_ADDR);
  if (mpuPresent_) mpuLastGood_ = millis();
  oledOk_ = probe(OLED_ADDR);
  if (oledOk_) oledLastGood_ = millis();
  last_ = millis();
}
void FaultMonitor::update(uint32_t now, bool adcFault, bool mpuHealthy) {
  adc_ = adcFault;
  mpuHealthy_ = mpuHealthy;
  if (now - last_ < I2C_CHECK_MS) return;
  last_ = now;
  if (probe(MPU_ADDR)) {
    mpuFail_ = 0; mpuPresent_ = true; mpuLastGood_ = millis();
  } else if (++mpuFail_ >= I2C_FAIL_COUNT) {
    mpuFail_ = I2C_FAIL_COUNT; mpuPresent_ = false;
  }
  if (probe(OLED_ADDR)) {
    oledFail_ = 0; oledOk_ = true; oledLastGood_ = millis();
  } else if (++oledFail_ >= I2C_FAIL_COUNT) {
    oledFail_ = I2C_FAIL_COUNT; oledOk_ = false;
  }
}
const char* FaultMonitor::text() const {
  if (adc_) return "ADC LINE FAULT";
  if (!mpuOk() && !oledOk_) return "I2C BUS FAULT";
  if (!mpuOk()) return "MPU FAULT";
  if (!oledOk_) return "OLED FAULT";
  return "CHECK HARDWARE";
}
