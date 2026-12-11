#pragma once
#include <Arduino.h>

class Buttons {
public:
  void begin();
  void update(uint32_t now);
  int pressed();
private:
  bool raw_[4] = {}, stable_[4] = {};
  uint32_t changed_[4] = {};
  uint8_t pending_ = 0;
};
