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
  void go(State s, uint32_t now);
  bool critical() const;
  const char* faultText() const;
  void setMsg(const char* m, uint32_t now);
  void clearPin();
  void addDigit(int k, uint32_t now);
  void startAlarm(uint32_t now, const char* event, const char* why);
  void enterFault(uint32_t now);
  void finishStartup(uint32_t now);
  bool sensorsClear() const;

  Buttons& b_; Sensors& s_; FaultMonitor& f_; ServoCtl& sv_; Buzzer& bz_; Storage& st_; Net& n_;
  State state_ = State::BOOT;
  char pin_[8] = {};
  uint8_t pinLen_ = 0;
  char msg_[24] = {};
  const char* method_ = "NONE";
  const char* event_ = "NONE";
  const char* why_ = "";
  bool envReady_ = false, recoverySent_ = false;
  uint32_t since_ = 0, armAt_ = 0, lastInput_ = 0, alarmEnd_ = 0, msgUntil_ = 0, netUp_ = 0, recoverySentAt_ = 0;
};
