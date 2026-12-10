#include "Net.h"
#include "Config.h"
#include "Telemetry.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <PubSubClient.h>

void Net::begin() {
  q_ = xQueueCreate(1, sizeof(Telemetry));
  xTaskCreatePinnedToCore(taskEntry, "net", 10240, this, 1, nullptr, 0);
}

void Net::publish(const Telemetry& t) {
  xQueueOverwrite(q_, &t);
}

bool Net::online() const {
  uint32_t ok = httpOkAt_;
  return mqtt_ || (ok != 0 && millis() - ok < 15000);
}

void Net::taskEntry(void* self) {
  static_cast<Net*>(self)->run();
}

void Net::run() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);

  WiFiClient tcp;
  PubSubClient mqtt(tcp);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setKeepAlive(15);
  mqtt.setSocketTimeout(3);
  mqtt.setBufferSize(512);

  WiFiClientSecure tls;
  if (strlen(HTTP_ROOT_CA) > 0) tls.setCACert(HTTP_ROOT_CA);
  else tls.setInsecure();

  uint32_t wifiBackoff = WIFI_BACKOFF_MIN_MS, nextWifi = 0;
  uint32_t mqttBackoff = MQTT_BACKOFF_MIN_MS, nextMqtt = 0;
  uint32_t lastPub = 0, lastHttp = 0;
  bool timeSet = false, haveLast = false;
  Telemetry last = {};
  char buf[420];

  for (;;) {
    uint32_t now = millis();

    if (WiFi.status() == WL_CONNECTED) {
      wifi_ = true;
      wifiBackoff = WIFI_BACKOFF_MIN_MS;
      if (!timeSet) {
        configTime(0, 0, "pool.ntp.org", "time.google.com");
        timeSet = true;
      }
    } else {
      wifi_ = false;
      mqtt_ = false;
      if (now >= nextWifi) {
        WiFi.disconnect();
        WiFi.begin(WIFI_SSID, WIFI_PASS);
        nextWifi = now + wifiBackoff;
        wifiBackoff = min(wifiBackoff * 2, WIFI_BACKOFF_MAX_MS);
      }
    }

    if (wifi_) {
      if (mqtt.connected()) {
        mqtt.loop();
        mqtt_ = true;
        mqttBackoff = MQTT_BACKOFF_MIN_MS;
      } else {
        mqtt_ = false;
        if (now >= nextMqtt) {
          if (mqtt.connect(MQTT_CLIENT_ID)) {
            mqtt_ = true;
            mqttBackoff = MQTT_BACKOFF_MIN_MS;
          } else {
            nextMqtt = millis() + mqttBackoff;
            mqttBackoff = min(mqttBackoff * 2, MQTT_BACKOFF_MAX_MS);
          }
        }
      }
    }

    Telemetry t;
    if (xQueuePeek(q_, &t, 0) == pdTRUE) {
      t.wifi = wifi_;
      t.mqtt = mqtt_;
      now = millis();
      bool changed = !haveLast || !sameCore(t, last);

      if (mqtt_) {
        if ((changed && now - lastPub >= TELEMETRY_MIN_GAP_MS) || now - lastPub >= TELEMETRY_PERIOD_MS) {
          lastPub = now;
          size_t n = buildJson(buf, sizeof(buf), t);
          if (n && mqtt.publish(MQTT_TOPIC, buf)) { last = t; haveLast = true; }
        }
      } else if (wifi_) {
        if ((changed && now - lastHttp >= 500) || now - lastHttp >= HTTP_PERIOD_MS) {
          lastHttp = now;
          size_t n = buildJson(buf, sizeof(buf), t);
          if (n) {
            HTTPClient http;
            http.setTimeout(HTTP_TIMEOUT_MS);
            if (http.begin(tls, HTTP_URL)) {
              http.addHeader("Content-Type", "application/json");
              int code = http.POST((uint8_t*)buf, n);
              http.end();
              if (code >= 200 && code < 300) {
                httpOkAt_ = millis();
                last = t;
                haveLast = true;
              }
            }
          }
        }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
}
