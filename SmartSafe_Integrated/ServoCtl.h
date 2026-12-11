#pragma once
#include <Arduino.h>
class ServoCtl {
public:
  void begin();
  void update(uint32_t now);
  void lock() { target_ = 0; }
  void unlock();
  void lockNow();
  void restoreUnlocked();
  int angle() const { return cur_; }  // commanded angle, not mechanical feedback
  bool healthy() const { return ok_; }
private:
  void write(int a);
  int cur_ = 0, target_ = 0, last_ = -1;
  uint32_t t_ = 0;
  bool ok_ = false;
};
