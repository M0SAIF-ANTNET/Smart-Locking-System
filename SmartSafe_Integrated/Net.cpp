#include "Net.h"
#include "Config.h"
#include "Telemetry.h"
#if ENABLE_NETWORK
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "src/PubSubClient/PubSubClient.h"
#endif

void Net::begin() {
#if ENABLE_NETWORK
  if (strlen(WIFI_SSID) == 0) {
    Serial.println("Network disabled: enter Wi-Fi SSID locally in Secrets.h");
    return;
  }
  q_ = xQueueCreate(1, sizeof(Telemetry));
  if (!q_) { Serial.println("Network queue allocation failed; local safe remains active"); return; }
  if (xTaskCreatePinnedToCore(taskEntry,"net",10240,this,1,nullptr,0) != pdPASS) {
    vQueueDelete(q_); q_ = nullptr;
    Serial.println("Network task failed; local safe remains active");
  }
#else
  Serial.println("OFFLINE BENCH MODE: set ENABLE_NETWORK=1 in Secrets.h after local tests");
#endif
}
void Net::publish(const Telemetry& t) {
  if (q_) xQueueOverwrite(q_, &t);
}
bool Net::online() const {
  uint32_t ok = httpOkAt_.load();
  return mqtt_.load() || (ok != 0 && millis()-ok < 15000);
}
void Net::taskEntry(void* self) {
  static_cast<Net*>(self)->run();
  vTaskDelete(nullptr);
}
void Net::run() {
#if ENABLE_NETWORK
  // No networking calls run in the safety loop.
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false);

  WiFiClient tcp;
  PubSubClient mqtt(tcp);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setKeepAlive(15);
  mqtt.setSocketTimeout(3);
  mqtt.setBufferSize(1024);
  char clientId[32];
  snprintf(clientId,sizeof(clientId),"tq%s-%06lX", TEAM_TOPIC_ID,
           (unsigned long)(ESP.getEfuseMac() & 0xffffffULL));

  WiFiClientSecure tls;
  const bool httpEnabled = strlen(HTTP_ROOT_CA) > 0;
  if (httpEnabled) tls.setCACert(HTTP_ROOT_CA);
  else Serial.println("HTTPS fallback disabled until the verified portal root CA is configured");

  uint32_t wifiBackoff=WIFI_BACKOFF_MIN_MS, nextWifi=0;
  uint32_t mqttBackoff=MQTT_BACKOFF_MIN_MS, nextMqtt=0;
  uint32_t lastPub=0,lastHttp=0;
  bool timeSet=false,haveLast=false;
  Telemetry last={};
  char buf[640];

  for (;;) {
    uint32_t now=millis();
    if (WiFi.status()==WL_CONNECTED) {
      if (!wifi_.exchange(true)) Serial.println("NET Wi-Fi connected");
      wifiBackoff=WIFI_BACKOFF_MIN_MS;
      if (!timeSet) {
        configTime(0,0,"pool.ntp.org","time.google.com");
        timeSet=true;
      }
    } else {
      if (wifi_.exchange(false)) {
        Serial.println("NET Wi-Fi lost");
        mqtt.disconnect();
      }
      mqtt_.store(false);
      if ((int32_t)(now-nextWifi)>=0) {
        WiFi.disconnect();
        WiFi.begin(WIFI_SSID,WIFI_PASS);
        nextWifi=now+wifiBackoff;
        wifiBackoff=min(wifiBackoff*2,WIFI_BACKOFF_MAX_MS);
      }
    }
    if (wifi_.load()) {
      if (mqtt.connected()) {
        mqtt_.store(mqtt.loop());
        mqttBackoff=MQTT_BACKOFF_MIN_MS;
      } else {
        mqtt_.store(false);
        if ((int32_t)(now-nextMqtt)>=0) {
          Serial.printf("NET MQTT trying %s:%u\n", MQTT_HOST, (unsigned)MQTT_PORT);
          if (mqtt.connect(clientId)) {
            mqtt_.store(true);
            mqttBackoff=MQTT_BACKOFF_MIN_MS;
            haveLast=false;
            Serial.printf("NET MQTT connected | topic=%s\n",MQTT_TOPIC);
          } else {
            const int rc = mqtt.state();
            Serial.printf("NET MQTT failed rc=%d\n", rc);
            if (rc == MQTT_CONNECT_FAILED) {
              IPAddress brokerIp;
              const int dns = WiFi.hostByName(MQTT_HOST, brokerIp);
              Serial.printf("NET MQTT DNS %s\n", dns == 1 ? "OK" : "FAILED");
            }
            nextMqtt=millis()+mqttBackoff;
            mqttBackoff=min(mqttBackoff*2,MQTT_BACKOFF_MAX_MS);
          }
        }
      }
    }
    Telemetry t;
    if (xQueuePeek(q_,&t,0)==pdTRUE) {
      t.wifi=wifi_.load();
      t.mqtt=mqtt_.load();
      now=millis();
      bool changed=!haveLast || !sameCore(t,last);
      if (t.mqtt) {
        if ((changed && now-lastPub>=TELEMETRY_MIN_GAP_MS) ||
            now-lastPub>=TELEMETRY_PERIOD_MS) {
          lastPub=now;
          size_t n=buildJson(buf,sizeof(buf),t);
          if (n && mqtt.publish(MQTT_TOPIC,(const uint8_t*)buf,(unsigned int)n)) {
            last=t;haveLast=true;
            if (strcmp(t.event, RECOVERY_EVENT) == 0) restoredPublished_.store(true);
          }
        }
      } else if (t.wifi && httpEnabled) {
        if ((changed && now-lastHttp>=500) || now-lastHttp>=HTTP_PERIOD_MS) {
          lastHttp=now;
          size_t n=buildJson(buf,sizeof(buf),t);
          if (n) {
            HTTPClient http;
            http.setTimeout(HTTP_TIMEOUT_MS);
            if (http.begin(tls,HTTP_URL)) {
              http.addHeader("Content-Type","application/json");
              int code=http.POST((uint8_t*)buf,n);
              http.end();
              if (code>=200 && code<300) {
                httpOkAt_.store(millis());
                last=t;haveLast=true;
            if (strcmp(t.event, RECOVERY_EVENT) == 0) restoredPublished_.store(true);
                Serial.printf("NET HTTP %d\n",code);
              }
            }
          }
        }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(20));
  }
#endif
}
