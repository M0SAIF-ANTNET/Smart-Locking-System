#include "Display.h"
#include "Config.h"

void Display::begin() {
  d_.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR, true, false);
  d_.clearDisplay();
  d_.setTextColor(SSD1306_WHITE);
  d_.setTextSize(2);
  d_.setCursor(0, 0);
  d_.print(TEAM_CODE);
  d_.setTextSize(1);
  d_.setCursor(0, 24);
  d_.print("Smart Safe booting");
  d_.display();
}

void Display::update(uint32_t now, const DisplayInfo& i, bool enabled) {
  if (!enabled || now - last_ < 250) return;
  last_ = now;
  d_.clearDisplay();
  d_.setTextColor(SSD1306_WHITE);
  d_.setTextSize(1);
  d_.setCursor(0, 0);
  d_.printf("%s W:%c M:%c", TEAM_CODE, i.wifi ? '+' : '-', i.mqtt ? '+' : '-');
  d_.setTextSize(2);
  d_.setCursor(0, 12);
  d_.print(i.title);
  d_.setTextSize(1);
  d_.setCursor(0, 32);
  d_.print(i.detail);
  if (i.showPin) {
    d_.setCursor(0, 43);
    d_.print("PIN: ");
    for (uint8_t k = 0; k < PIN_LEN; k++) d_.print(k < i.pinLen ? '*' : '_');
  }
  d_.setCursor(0, 56);
  d_.printf("FAIL %u/%u  LDR %d", i.failed, MAX_FAILED, i.ldr);
  d_.display();
}
