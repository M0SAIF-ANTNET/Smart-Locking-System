#include "Telemetry.h"
#include <string.h>
#include "Config.h"

size_t buildJson(char* out, size_t cap, const Telemetry& t) {
  int n = snprintf(out, cap,
    "{\"safe_state\":\"%s\",\"tamper_alert\":%s,\"failed_attempts\":%u,"
    "\"ambient_sensor_value\":%d,\"servo_angle\":%d,"
    "\"event\":\"%s\",\"last_unlock_method\":\"%s\",\"team_code\":\"%s\",\"fsm_state\":\"%s\","
    "\"mpu6050_connected\":%s,\"oled_connected\":%s,\"tilt_detected\":%s,\"adc_fault\":%s,"
    "\"wifi_connected\":%s,\"mqtt_connected\":%s,\"uptime_ms\":%lu,\"topic\":\"%s\"}",
    t.safeState, t.tamper ? "true" : "false", t.failed, t.ambient, t.servo,
    t.event, t.unlockMethod, TEAM_CODE, t.fsmState,
    t.mpuOk ? "true" : "false", t.oledOk ? "true" : "false",
    t.tilt ? "true" : "false", t.adcFault ? "true" : "false",
    t.wifi ? "true" : "false", t.mqtt ? "true" : "false", (unsigned long)t.uptime, MQTT_TOPIC);
  return (n < 0 || (size_t)n >= cap) ? 0 : (size_t)n;
}

bool sameCore(const Telemetry& a, const Telemetry& b) {
  return strcmp(a.safeState, b.safeState) == 0 && strcmp(a.fsmState,b.fsmState) == 0 && strcmp(a.event,b.event) == 0 && a.tamper == b.tamper &&
         a.failed == b.failed && a.servo == b.servo && a.adcFault == b.adcFault &&
         a.mpuOk == b.mpuOk && a.oledOk == b.oledOk;
}
