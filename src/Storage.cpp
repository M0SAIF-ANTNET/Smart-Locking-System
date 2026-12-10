#include "Storage.h"
#include "Config.h"

void Storage::begin() {
  p_.begin(NVS_NAMESPACE, false);
  failed_ = p_.getUChar("failed", 0);
  lockout_ = p_.getBool("lockout", false);
}

void Storage::setFailed(uint8_t v) {
  if (v == failed_) return;
  failed_ = v;
  p_.putUChar("failed", v);
}

void Storage::setLockout(bool v) {
  if (v == lockout_) return;
  lockout_ = v;
  p_.putBool("lockout", v);
}
