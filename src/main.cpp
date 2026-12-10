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
Safe safe(buttons, sensors, faults, servo, buzzer, storage, net);

static uint32_t lastTel = 0, lastDbg = 0;

void setup() {
  Serial.begin(115200);
  servo.begin();
  buzzer.begin();
  buttons.begin();
  Wire.begin(Pin::SDA, Pin::SCL);
  Wire.setClock(400000);
  Wire.setTimeOut(20);
  sensors.begin();
  faults.begin();
  storage.begin();
  display.begin();
  net.begin();
  safe.begin(millis());
}

void loop() {
  uint32_t now = millis();

  buttons.update(now);
  sensors.update(now, faults.mpuOk());

  bool mpuWas = faults.mpuOk(), oledWas = faults.oledOk();
  faults.update(now, sensors.adcFault());
  if (!mpuWas && faults.mpuOk()) sensors.initMpu();
  if (!oledWas && faults.oledOk()) display.begin();

  safe.update(now);
  servo.update(now);
  buzzer.update(now);
  display.update(now, safe.displayInfo(now), faults.oledOk());

  if (now - lastTel >= 50) {
    lastTel = now;
    net.publish(safe.telemetry(now));
  }

  if (now - lastDbg >= 1000) {
    lastDbg = now;
    Serial.printf("state=%d ldr=%d raw=%d tilt=%d motion=%d mpu=%d oled=%d wifi=%d mqtt=%d\n",
                  (int)safe.state(), sensors.ldr(), sensors.rawLdr(), sensors.tilt(),
                  sensors.motion(), faults.mpuOk(), faults.oledOk(), net.wifiUp(), net.mqttUp());
  }
}
