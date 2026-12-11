#include "Storage.h"
#include "Config.h"

void Storage::begin() {
  healthy_ = p_.begin(NVS_NAMESPACE, false);
  if (!healthy_) { alarm_ = true; unlocked_ = false; Serial.println("NVS OPEN FAILED; unlocking disabled"); return; }
  failed_ = p_.getUChar("failed", 0);
  // Keep the known-good namespace and legacy alarm flag: an old lockout survives upgrading.
  alarm_ = p_.getBool("lockout", false);
  unlocked_ = p_.getBool("unlocked", false);
}
void Storage::setFailed(uint8_t v) {
  if (v == failed_) return;
  failed_ = v;
  if (healthy_ && p_.putUChar("failed", v) != sizeof(uint8_t)) healthy_ = false;
}
void Storage::setAlarm(bool v) {
  if (v == alarm_) return;
  alarm_ = v;
  if (healthy_ && p_.putBool("lockout", v) != sizeof(bool)) healthy_ = false;
}
void Storage::setUnlocked(bool v) {
  if (v == unlocked_) return;
  unlocked_ = v;
  if (healthy_ && p_.putBool("unlocked", v) != sizeof(bool)) healthy_ = false;
}
