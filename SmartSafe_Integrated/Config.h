#pragma once
#include <Arduino.h>
#include "Secrets.h"

// ---- Team / portal (verify with organizers) ----
#define TEAM_CODE "TQ 001"
#define TEAM_TOPIC_ID "01"
#define TEAM_HTTP_ID  "1"
constexpr char MQTT_HOST[] = "broker.hivemq.com";
constexpr uint16_t MQTT_PORT = 1883;
constexpr char MQTT_TOPIC[] = "techquest2026/smartsafe/team-" TEAM_TOPIC_ID "/status";
constexpr char HTTP_URL[] = "https://techquest-portal-production.up.railway.app/api/telemetry/" TEAM_HTTP_ID;
constexpr char NVS_NAMESPACE[] = "tq-safe-" TEAM_TOPIC_ID;

// ---- Authentication ----
constexpr uint8_t PIN_LEN = 4;
static_assert(sizeof(SAFE_PIN) - 1 == PIN_LEN, "SAFE_PIN length must equal PIN_LEN");
static_assert(SAFE_PIN[0]>='1' && SAFE_PIN[0]<='4' && SAFE_PIN[1]>='1' && SAFE_PIN[1]<='4' && SAFE_PIN[2]>='1' && SAFE_PIN[2]<='4' && SAFE_PIN[3]>='1' && SAFE_PIN[3]<='4', "SAFE_PIN digits must be 1-4");
constexpr uint8_t MAX_FAILED = 3;
// Fast bench demonstration; set false for the official 30-second alarm.
constexpr bool DEMO_FAST_ALARM = true;
constexpr uint32_t ALARM_MS = DEMO_FAST_ALARM ? 10000UL : 30000UL;
constexpr uint32_t RECOVERY_EVENT_MS = 60000;
constexpr char RECOVERY_EVENT[] = "STATE_RESTORED_UNLOCKED";
constexpr uint32_t PIN_TIMEOUT_MS = 8000;
constexpr uint32_t AUTH_PENDING_MS = 400;
constexpr uint32_t ENV_TIMEOUT_MS = 15000;
constexpr uint32_t ENV_STABLE_MS = 1000;
constexpr uint32_t UNLOCK_HOLD_MS = 300000;
constexpr uint32_t ARM_DELAY_MS = 2500;
constexpr uint32_t NET_DEGRADED_MS = 10000;
constexpr uint32_t MSG_MS = 1500;

// ---- LDR (GPIO34, ADC1) ----
// Actual bench readings: uncovered 1000-1500, covered 1500-2500.
// Provisional ON = 1800, OFF = 1600; verify after mounting.
constexpr int ENV_THRESHOLD = 1700;
constexpr int ENV_HYST = 100;
constexpr bool ENV_ACTIVE_HIGH = true;
constexpr int ADC_FAULT_LOW = 10;
constexpr int ADC_FAULT_HIGH = 4085;
constexpr uint8_t ADC_FAULT_SAMPLES = 3;
constexpr uint32_t ADC_SAMPLE_MS = 10;
constexpr uint8_t ADC_AVG = 8;

// ---- I2C ----
constexpr uint8_t OLED_ADDR = 0x3C;
constexpr uint8_t MPU_ADDR = 0x68;
constexpr uint32_t I2C_CHECK_MS = 50;
constexpr uint32_t I2C_CLOCK_HZ = 100000;
constexpr uint16_t I2C_TIMEOUT_MS = 20;
constexpr uint8_t I2C_FAIL_COUNT = 1;

// ---- Tamper ----
constexpr int TILT_ACTIVE_LEVEL = HIGH; // normal LOW; tamper HIGH
constexpr uint32_t TILT_DEBOUNCE_MS = 50;
constexpr uint32_t MPU_SAMPLE_MS = 5; // attempt interval; actual loop timing varies
constexpr uint32_t MPU_MOTION_SAMPLE_MS = 20;
constexpr float MPU_SHOCK_G = 1.85f;
constexpr float MPU_ACCEL_DELTA_G = 0.35f;
constexpr float MPU_GYRO_DPS = 80.0f;
constexpr uint8_t MPU_HITS = 3;
constexpr float MPU_TILT_DEG = 15.0f;
constexpr uint8_t MPU_REF_SAMPLES = 20;
constexpr uint32_t MPU_RETRY_MS = 1000;

// ---- Servo / buttons ----
constexpr int SERVO_LOCKED = 0;
constexpr int SERVO_UNLOCKED = 90;
// Use the pulse endpoints verified in the hardware diagnostic, not library defaults.
constexpr uint16_t SERVO_LOCK_US = 1000;
constexpr uint16_t SERVO_UNLOCK_US = 2000;
constexpr uint32_t SERVO_STEP_MS = 12;
constexpr int BTN_ACTIVE_LEVEL = LOW;
constexpr uint32_t BTN_DEBOUNCE_MS = 30;

// ---- Network ----
constexpr uint32_t WIFI_BACKOFF_MIN_MS = 8000;
constexpr uint32_t WIFI_BACKOFF_MAX_MS = 60000;
constexpr uint32_t MQTT_BACKOFF_MIN_MS = 2000;
constexpr uint32_t MQTT_BACKOFF_MAX_MS = 30000;
constexpr uint32_t TELEMETRY_PERIOD_MS = 2000;
constexpr uint32_t TELEMETRY_MIN_GAP_MS = 150;
constexpr uint32_t HTTP_PERIOD_MS = 3000;
constexpr uint16_t HTTP_TIMEOUT_MS = 4000;
