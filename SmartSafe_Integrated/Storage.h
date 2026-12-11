#pragma once
#include <Arduino.h>
#include <Preferences.h>

class Storage {
public:
  void begin();
  uint8_t failed() const { return failed_; }
  bool alarm() const { return alarm_; }
  bool unlocked() const { return unlocked_; }
  bool healthy() const { return healthy_; }
  void setFailed(uint8_t v);
  void setAlarm(bool v);
  void setUnlocked(bool v);
private:
  Preferences p_;
  uint8_t failed_ = 0;
  bool alarm_ = false, unlocked_ = false;
  bool healthy_ = false;
};
