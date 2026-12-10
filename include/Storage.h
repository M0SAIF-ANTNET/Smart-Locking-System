#pragma once
#include <Arduino.h>
#include <Preferences.h>

class Storage {
public:
  void begin();
  uint8_t failed() const { return failed_; }
  bool lockout() const { return lockout_; }
  void setFailed(uint8_t v);
  void setLockout(bool v);
private:
  Preferences p_;
  uint8_t failed_ = 0;
  bool lockout_ = false;
};
