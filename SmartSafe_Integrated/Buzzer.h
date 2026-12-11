#pragma once
#include <Arduino.h>

enum class Beep : uint8_t { BOOT, PRESS, PIN_OK, AUTH_OK, AUTH_FAIL, LOCKOUT, TAMPER, SENSOR_FAULT, LOCKED };

struct BeepStep { uint16_t f; uint16_t ms; };

class Buzzer {
public:
  void begin();
  void update(uint32_t now);
  void play(Beep b, bool loop = false);
  void stop();
  bool healthy() const { return ok_; }
private:
  void startStep(uint32_t now);
  const BeepStep* s_ = nullptr;
  uint8_t n_ = 0, i_ = 0;
  bool playing_ = false, loop_ = false;
  uint32_t end_ = 0;
  bool ok_ = false;
};
