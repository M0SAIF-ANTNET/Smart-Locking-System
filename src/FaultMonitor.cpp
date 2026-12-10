#include "FaultMonitor.h"
#include "Config.h"
#include "PinConfig.h"
#include <Wire.h>

bool FaultMonitor::probe(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

void FaultMonitor::begin() {
  mpuOk_ = probe(MPU_ADDR);
  oledOk_ = probe(OLED_ADDR);
}

void FaultMonitor::update(uint32_t now, bool adcFault) {
  adc_ = adcFault;
  if (now - last_ < I2C_CHECK_MS) return;
  last_ = now;

  if (probe(MPU_ADDR)) { mpuFail_ = 0; mpuOk_ = true; }
  else if (++mpuFail_ >= I2C_FAIL_COUNT) { mpuFail_ = I2C_FAIL_COUNT; mpuOk_ = false; }

  if (probe(OLED_ADDR)) { oledFail_ = 0; oledOk_ = true; }
  else if (++oledFail_ >= I2C_FAIL_COUNT) { oledFail_ = I2C_FAIL_COUNT; oledOk_ = false; }

  if ((!mpuOk_ || !oledOk_) && now - lastRecover_ >= 1000) {
    lastRecover_ = now;
    Wire.end();
    Wire.begin(Pin::SDA, Pin::SCL);
    Wire.setClock(400000);
    Wire.setTimeOut(20);
  }
}

const char* FaultMonitor::text() const {
  if (adc_) return "ADC LINE FAULT";
  if (!mpuOk_ && !oledOk_) return "I2C BUS FAULT";
  if (!mpuOk_) return "MPU6050 LOST";
  return "OLED LOST";
}
