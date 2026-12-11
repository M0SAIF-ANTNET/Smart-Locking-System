// TQ 001: teammate v1.7 recovery/alarm features integrated into the known-good hardware build.
#include <Arduino.h>
#include <Wire.h>
#include "PinConfig.h"
#include "Config.h"
#include "Buttons.h"
#include "Sensors.h"
#include "FaultMonitor.h"
#include "ServoCtl.h"
#include "Buzzer.h"
#include "Display.h"
#include "Storage.h"
#include "Net.h"
#include "Safe.h"

Buttons buttons;
Sensors sensors;
FaultMonitor faults;
ServoCtl servo;
Buzzer buzzer;
Display display;
Storage storage;
Net net;
Safe safe(buttons,sensors,faults,servo,buzzer,storage,net);
static uint32_t lastTel = 0, lastDbg = 0;

void setup() {
  Serial.begin(115200);
  // Establish the lock and distinct PWM timers before I2C or networking.
  servo.begin();
  buzzer.begin();
  buttons.begin();
  Wire.begin(Pin::SDA, Pin::SCL, I2C_CLOCK_HZ);
  Wire.setTimeOut(I2C_TIMEOUT_MS);
  sensors.begin();
  faults.begin(sensors.mpuHealthy());
  storage.begin();
  if (!faults.oledOk() || !display.begin()) faults.oledFailure();
  safe.begin(millis());
  net.begin();
  Serial.printf("TQ integrated | LDR ON=%d OFF=%d | tilt active=%s | network build=%d\n",
      ENV_THRESHOLD+ENV_HYST, ENV_THRESHOLD-ENV_HYST,
      TILT_ACTIVE_LEVEL==LOW?"LOW":"HIGH", ENABLE_NETWORK);
  Serial.printf("v1.7 | alarm=%lu ms | DEMO FAST=%d | unlocked hold=%lu ms\n", (unsigned long)ALARM_MS, DEMO_FAST_ALARM, (unsigned long)UNLOCK_HOLD_MS);
  Serial.println("Keep IMU stationary during initialization.");
}

void loop() {
  uint32_t now = millis();
  buttons.update(now);
  sensors.update(now, faults.mpuPresent());
  bool oledWas = faults.oledOk();
  now = millis();
  faults.update(now, sensors.adcFault(), sensors.mpuHealthy());
  now = millis();
  // Always process the safety FSM before display work.
  safe.update(now);
  servo.update(now);
  buzzer.update(now);

  // Display reinitialization is only needed after a recorded OLED fault.
  if (!oledWas && faults.oledOk() && !display.begin()) faults.oledFailure();
  if (!display.update(millis(), safe.displayInfo(millis()), faults.oledOk())) {
    faults.oledFailure();
    safe.update(millis());
  }
  now = millis();
  if (now - lastTel >= 50) {
    lastTel = now;
    net.publish(safe.telemetry(now));
  }
  if (now - lastDbg >= 1000) {
    lastDbg = now;
    Serial.printf("t=%lu state=%d ldr=%d raw=%d env=%d tiltRaw=%s tiltTamper=%d motion=%d shock=%d mpu=%d id=0x%02X ref=%d g=%.2f angle=%.1f oled=%d servoCMD=%d wifi=%d mqtt=%d alarm=%d savedUnlocked=%d event=%s\n",
      (unsigned long)now,(int)safe.state(),sensors.ldr(),sensors.rawLdr(),sensors.envActive(),
      digitalRead(Pin::TILT)==HIGH?"HIGH":"LOW",sensors.tilt(),sensors.motion(),sensors.shock(),
      faults.mpuOk(),sensors.identity(),sensors.refReady(),sensors.accelG(),sensors.angleDeg(),
      faults.oledOk(),servo.angle(),net.wifiUp(),net.mqttUp(),storage.alarm(),storage.unlocked(),safe.telemetry(now).event);
  }
}
