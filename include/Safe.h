#pragma once
#include <Arduino.h>
#include "Types.h"
#include "Buttons.h"
#include "Sensors.h"
#include "FaultMonitor.h"
#include "ServoCtl.h"
#include "Buzzer.h"
#include "Storage.h"
#include "Net.h"
#include "Config.h"

class Safe {
public:
  Safe(Buttons& b, Sensors& s, FaultMonitor& f, ServoCtl& sv, Buzzer& bz, Storage& st, Net& n)
    : b_(b), s_(s), f_(f), sv_(sv), bz_(bz), st_(st), n_(n) {}
  void begin(uint32_t now);
  void update(uint32_t now);
  State state() const { return state_; }
  Telemetry telemetry(uint32_t now) const;
  DisplayInfo displayInfo(uint32_t now) const;
private:
  void go(State s, uint32_t now) { state_ = s; since_ = now; }
  void setMsg(const char* m, uint32_t now);
  void clearPin();
  void addDigit(int k, uint32_t now);
  void startLockout(uint32_t now);
  void enterIdle(uint32_t now);
  void enterTamper(uint32_t now);
  void enterFault(uint32_t now);

  Buttons& b_; Sensors& s_; FaultMonitor& f_; ServoCtl& sv_; Buzzer& bz_; Storage& st_; Net& n_;
  State state_ = State::BOOT;
  char pin_[8] = {};
  uint8_t pinLen_ = 0;
  char msg_[24] = {};
  const char* method_ = "NONE";
  bool clearing_ = false;
  uint32_t since_ = 0, armAt_ = 0, lastInput_ = 0, lockoutEnd_ = 0, clearSince_ = 0, msgUntil_ = 0, netUp_ = 0;
};
