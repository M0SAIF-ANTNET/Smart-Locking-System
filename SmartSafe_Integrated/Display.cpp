#include "Display.h"
#include "Config.h"

bool Display::commands(const uint8_t* data, size_t n) {
  Wire.beginTransmission(OLED_ADDR);
  Wire.write((uint8_t)0x00);
  Wire.write(data, n);
  return Wire.endTransmission() == 0;
}
bool Display::begin() {
  ready_ = frame_ = false;
  Wire.beginTransmission(OLED_ADDR);
  if (Wire.endTransmission() != 0) return false;
  // Same initialization path as the proven hardware diagnostic; Wire already configured.
  if (!d_.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR, false, false)) return false;
  d_.setTextColor(SSD1306_WHITE);
  d_.setTextWrap(false);
  Wire.beginTransmission(OLED_ADDR);
  if (Wire.endTransmission() != 0) return false;
  last_ = millis() - 250;
  ready_ = true;
  return true;
}
void Display::draw(const DisplayInfo& i) {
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
    for (uint8_t k=0; k<PIN_LEN; k++) d_.print(k < i.pinLen ? '*' : '_');
  }
  d_.setCursor(0, 56);
  d_.printf("FAIL %u/%u LDR %d", i.failed, MAX_FAILED, i.ldr);
}
bool Display::update(uint32_t now, const DisplayInfo& i, bool enabled) {
  if (!enabled) { ready_ = frame_ = false; return true; }
  if (!ready_) return false;
  if (!frame_) {
    if (now - last_ < 250) return true;
    last_ = now;
    draw(i);
    const uint8_t addr[] = {0x20,0x00,0x22,0,7,0x21,0,127};
    if (!commands(addr,sizeof(addr))) { ready_ = false; return false; }
    offset_ = 0;
    frame_ = true;
    return true;
  }
  // One small transaction per loop, allowing the fault watchdog to run between chunks.
  const uint16_t left = 1024 - offset_;
  const size_t n = left > 24 ? 24 : left;
  Wire.beginTransmission(OLED_ADDR);
  Wire.write((uint8_t)0x40);
  Wire.write(d_.getBuffer()+offset_,n);
  if (Wire.endTransmission() != 0) { ready_ = frame_ = false; return false; }
  offset_ += n;
  if (offset_ >= 1024) frame_ = false;
  return true;
}
