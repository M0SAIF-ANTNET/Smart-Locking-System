#pragma once
#include <Arduino.h>

enum class State : uint8_t {
  BOOT, INITIALIZING, LOCKED, PIN_ENTRY, AUTHENTICATION_PENDING,
  ENVIRONMENT_VERIFICATION, UNLOCKED, TAMPER_ALARM, LOCKOUT, SENSOR_FAULT,
  NETWORK_DEGRADED
};

struct Telemetry {
  const char* safeState;
  const char* fsmState;
  const char* unlockMethod;
  const char* event;
  bool tamper;
  uint8_t failed;
  int ambient;
  int servo;
  bool mpuOk, oledOk, tilt, adcFault, wifi, mqtt;
  uint32_t uptime;
};

struct DisplayInfo {
  const char* title;
  char detail[24];
  uint8_t pinLen;
  bool showPin;
  uint8_t failed;
  int ldr;
  bool wifi, mqtt;
};
