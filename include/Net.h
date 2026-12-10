#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "Types.h"

class Net {
public:
  void begin();
  void publish(const Telemetry& t);
  bool wifiUp() const { return wifi_; }
  bool mqttUp() const { return mqtt_; }
  bool online() const;
private:
  static void taskEntry(void* self);
  void run();
  QueueHandle_t q_ = nullptr;
  volatile bool wifi_ = false, mqtt_ = false;
  volatile uint32_t httpOkAt_ = 0;
};
