#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "Types.h"
class Display {
public:
  Display() : d_(128, 64, &Wire, -1, 100000UL, 100000UL) {}
  bool begin();
  bool update(uint32_t now, const DisplayInfo& info, bool enabled);
private:
  void draw(const DisplayInfo& info);
  bool commands(const uint8_t* data, size_t n);
  Adafruit_SSD1306 d_;
  uint32_t last_ = 0;
  uint16_t offset_ = 0;
  bool ready_ = false, frame_ = false;
};
