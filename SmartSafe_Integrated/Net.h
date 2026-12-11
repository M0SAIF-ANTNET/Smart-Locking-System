#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <atomic>
#include "Types.h"

class Net {
public:
  void begin();
  void publish(const Telemetry& t);
  bool wifiUp() const { return wifi_.load(); }
  bool mqttUp() const { return mqtt_.load(); }
  bool online() const;
  bool restoredEventPublished() const { return restoredPublished_.load(); }
private:
  static void taskEntry(void* self);
  void run();
  QueueHandle_t q_ = nullptr;
  std::atomic<bool> wifi_{false}, mqtt_{false}, restoredPublished_{false};
  std::atomic<uint32_t> httpOkAt_{0};
};
