#pragma once
#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "Types.h"

class Display {
public:
  Display() : d_(128, 64, &Wire, -1, 400000UL, 400000UL) {}
  void begin();
  void update(uint32_t now, const DisplayInfo& i, bool enabled);
private:
  Adafruit_SSD1306 d_;
  uint32_t last_ = 0;
};
