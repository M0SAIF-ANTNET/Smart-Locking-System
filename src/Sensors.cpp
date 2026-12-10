#include "Sensors.h"
#include "PinConfig.h"
#include <Wire.h>
#include <math.h>

void Sensors::begin() {
  pinMode(Pin::LDR, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(Pin::LDR, ADC_11db);
  pinMode(Pin::TILT, INPUT_PULLUP);
  for (int i = 0; i < ADC_AVG; i++) buf_[i] = analogRead(Pin::LDR);
  initMpu();
}

bool Sensors::initMpu() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0x00);
  if (Wire.endTransmission() != 0) return false;
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x1C);
  Wire.write(0x08);
  return Wire.endTransmission() == 0;
}

bool Sensors::readMpu() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)MPU_ADDR, 6) != 6) return false;
  int16_t v[3];
  for (int i = 0; i < 3; i++) {
    int hi = Wire.read();
    int lo = Wire.read();
    v[i] = (int16_t)((hi << 8) | lo);
  }
  float ax = v[0] / 8192.0f, ay = v[1] / 8192.0f, az = v[2] / 8192.0f;
  shock_ = sqrtf(ax * ax + ay * ay + az * az) > MPU_SHOCK_G;
  return true;
}

void Sensors::update(uint32_t now, bool mpuPresent) {
  if (now - lastAdc_ >= ADC_SAMPLE_MS) {
    lastAdc_ = now;
    raw_ = analogRead(Pin::LDR);
    buf_[idx_] = raw_;
    idx_ = (idx_ + 1) % ADC_AVG;
    long sum = 0;
    for (int i = 0; i < ADC_AVG; i++) sum += buf_[i];
    avg_ = sum / ADC_AVG;

    if (raw_ < ADC_FAULT_LOW || raw_ > ADC_FAULT_HIGH) {
      if (adcBad_ < 255) adcBad_++;
    } else {
      adcBad_ = 0;
    }
    adcFault_ = adcBad_ >= ADC_FAULT_SAMPLES;

    int v = ENV_ACTIVE_HIGH ? avg_ : 4095 - avg_;
    if (!env_ && v >= ENV_THRESHOLD + ENV_HYST) { env_ = true; envSince_ = now; }
    else if (env_ && v <= ENV_THRESHOLD - ENV_HYST) env_ = false;
    if (adcFault_) env_ = false;
  }

  bool t = digitalRead(Pin::TILT) == TILT_ACTIVE_LEVEL;
  if (t != tiltRaw_) { tiltRaw_ = t; tiltChange_ = now; }
  else if (now - tiltChange_ >= TILT_DEBOUNCE_MS) tilt_ = t;

  if (!mpuPresent) {
    shock_ = false;
  } else if (now - lastMpu_ >= MPU_SAMPLE_MS) {
    lastMpu_ = now;
    if (!readMpu()) shock_ = false;
  }
}
