#include "Buttons.h"
#include "Config.h"
#include "PinConfig.h"

void Buttons::begin() {
  for (int i = 0; i < 4; i++) pinMode(Pin::BTN[i], INPUT_PULLUP);
}

void Buttons::update(uint32_t now) {
  for (int i = 0; i < 4; i++) {
    bool p = digitalRead(Pin::BTN[i]) == BTN_ACTIVE_LEVEL;
    if (p != raw_[i]) {
      raw_[i] = p;
      changed_[i] = now;
    } else if (p != stable_[i] && now - changed_[i] >= BTN_DEBOUNCE_MS) {
      stable_[i] = p;
      if (p) pending_ |= (1 << i);
    }
  }
}

int Buttons::pressed() {
  if (!pending_) return -1;
  for (int i = 0; i < 4; i++) {
    if (pending_ & (1 << i)) {
      pending_ &= ~(1 << i);
      return i;
    }
  }
  return -1;
}
