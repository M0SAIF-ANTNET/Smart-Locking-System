#include "Storage.h"
#include "Config.h"

void Storage::begin() {
  p_.begin(NVS_NAMESPACE, false);
  failed_ = p_.getUChar("failed", 0);
  alarm_ = p_.getBool("alarm", false);
  unlocked_ = p_.getBool("unlocked", false);
}

void Storage::setFailed(uint8_t v) {
  if (v == failed_) return;
  failed_ = v;
  p_.putUChar("failed", v);
}

void Storage::setAlarm(bool v) {
  if (v == alarm_) return;
  alarm_ = v;
  p_.putBool("alarm", v);
}

void Storage::setUnlocked(bool v) {
  if (v == unlocked_) return;
  unlocked_ = v;
  p_.putBool("unlocked", v);
}
