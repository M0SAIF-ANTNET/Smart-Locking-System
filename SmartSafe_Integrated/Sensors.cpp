#include "Sensors.h"
#include "PinConfig.h"
#include <Wire.h>
#include <math.h>

void Sensors::begin() {
  bootAt_ = millis();
  pinMode(Pin::LDR, INPUT);
  analogReadResolution(12);
  analogSetPinAttenuation(Pin::LDR, ADC_11db);
  pinMode(Pin::TILT, INPUT_PULLUP);
  long sum = 0;
  for (int i = 0; i < ADC_AVG; i++) {
    raw_ = buf_[i] = analogRead(Pin::LDR);
    sum += buf_[i];
  }
  avg_ = sum / ADC_AVG;
  initMpu();
}
bool Sensors::writeReg(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}
bool Sensors::readRegs(uint8_t reg, uint8_t* out, size_t len) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(MPU_ADDR, len, true) != len) {
    while (Wire.available()) Wire.read();
    return false;
  }
  for (size_t i=0; i<len; ++i) {
    int v = Wire.read();
    if (v < 0) return false;
    out[i] = (uint8_t)v;
  }
  return true;
}
bool Sensors::initMpu() {
  lastInit_ = millis();
  configured_ = mpuHealthy_ = false;
  hits_ = 0; motion_ = shock_ = false;
  if (!refReady_) { refCount_ = 0; rx_ = ry_ = rz_ = 0; }
  if (!readRegs(0x75, &identity_, 1) || (identity_ != 0x68 && identity_ != 0x70)) {
    Serial.printf("MPU WHO_AM_I 0x%02X invalid/missing\n", identity_);
    return false;
  }
  if (!writeReg(0x6B, 0x01) || !writeReg(0x6C, 0) ||
      !writeReg(0x1C, 0x08) || !writeReg(0x1B, 0) || !writeReg(0x1A, 0x03)) return false;
  if (identity_ == 0x70 && !writeReg(0x1D, 0x03)) return false;
  configured_ = mpuHealthy_ = true;
  readyAt_ = millis() + 100;
  Serial.printf("MPU WHO_AM_I 0x%02X configured\n", identity_);
  return true;
}
bool Sensors::readMpu(uint32_t now) {
  uint8_t bytes[14];
  if (!readRegs(0x3B, bytes, sizeof(bytes))) return false;
  int16_t v[7];
  for (int i=0; i<7; ++i)
    v[i] = (int16_t)((uint16_t)bytes[2*i] << 8 | bytes[2*i+1]);
  // An all-zero inertial frame is not a valid stationary gravity sample.
  if (v[0] == 0 && v[1] == 0 && v[2] == 0 && v[4] == 0 && v[5] == 0 && v[6] == 0) return false;
  float ax = v[0] / 8192.0f, ay = v[1] / 8192.0f, az = v[2] / 8192.0f;
  float gx = v[4] / 131.0f, gy = v[5] / 131.0f, gz = v[6] / 131.0f;
  g_ = sqrtf(ax*ax + ay*ay + az*az);
  float gyro = sqrtf(gx*gx + gy*gy + gz*gz);
  shock_ = g_ > MPU_SHOCK_G;
  mpuLastGood_ = millis();
  if (!refReady_) {
    if (now - bootAt_ < 500 || g_ < 0.8f || g_ > 1.2f || gyro > 20.0f) {
      refCount_ = 0; rx_ = ry_ = rz_ = 0;
      return true;
    }
    rx_ += ax; ry_ += ay; rz_ += az;
    if (++refCount_ >= MPU_REF_SAMPLES) {
      float norm = sqrtf(rx_*rx_ + ry_*ry_ + rz_*rz_);
      if (norm > 0.1f) {
        rx_ /= norm; ry_ /= norm; rz_ /= norm;
        refReady_ = true;
        Serial.println("MPU stationary reference ready");
      } else { refCount_ = 0; rx_ = ry_ = rz_ = 0; }
    }
    return true;
  }
  if (g_ > 0.1f) {
    float cosA = constrain((ax*rx_ + ay*ry_ + az*rz_) / g_, -1.0f, 1.0f);
    angle_ = acosf(cosA) * 57.2957795f;
  } else angle_ = 180.0f;
  // Maintain the tested slower-motion debounce; single-sample shock is independent.
  if (now - lastMotion_ >= MPU_MOTION_SAMPLE_MS) {
    lastMotion_ = now;
    if (fabsf(g_ - 1.0f) > MPU_ACCEL_DELTA_G || gyro > MPU_GYRO_DPS || angle_ > MPU_TILT_DEG) {
      if (hits_ < 255) hits_++;
    } else hits_ = 0;
    motion_ = hits_ >= MPU_HITS;
  }
  return true;
}
void Sensors::update(uint32_t now, bool mpuPresent) {
  if (now - lastAdc_ >= ADC_SAMPLE_MS) {
    lastAdc_ = now;
    raw_ = analogRead(Pin::LDR);
    buf_[idx_] = raw_;
    idx_ = (idx_ + 1) % ADC_AVG;
    long sum = 0;
    for (int i=0; i<ADC_AVG; ++i) sum += buf_[i];
    avg_ = sum / ADC_AVG;
    if (rawRailBad()) {
      if (adcBad_ < 255) adcBad_++;
      // Immediately disqualify the environmental factor, even before fault debounce.
      env_ = false;
    } else {
      adcBad_ = 0;
      adcLastGood_ = millis();
      int value = ENV_ACTIVE_HIGH ? avg_ : 4095 - avg_;
      if (!env_ && value >= ENV_THRESHOLD + ENV_HYST) { env_ = true; envSince_ = now; }
      else if (env_ && value <= ENV_THRESHOLD - ENV_HYST) env_ = false;
    }
    adcFault_ = adcBad_ >= ADC_FAULT_SAMPLES;
  }
  bool tilted = digitalRead(Pin::TILT) == TILT_ACTIVE_LEVEL;
  if (tilted != tiltRaw_) { tiltRaw_ = tilted; tiltChange_ = now; }
  else if (now - tiltChange_ >= TILT_DEBOUNCE_MS) tilt_ = tilted;

  if (!mpuPresent) {
    configured_ = mpuHealthy_ = motion_ = shock_ = false;
    hits_ = 0;
  } else if (!configured_) {
    if (now - lastInit_ >= MPU_RETRY_MS) initMpu();
  } else if ((int32_t)(now - readyAt_) >= 0 && now - lastMpu_ >= MPU_SAMPLE_MS) {
    lastMpu_ = now;
    if (!readMpu(now)) {
      configured_ = mpuHealthy_ = motion_ = shock_ = false;
      lastInit_ = now;
      hits_ = 0;
    } else mpuHealthy_ = true;
  }
}
