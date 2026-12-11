# TQ 001 | Smart IoT Multi-Factor Safe Lock | v1.7 integrated

Built from the physically tested v1.2 integration and teammate v1.7 (2530a5e).
Original working firmware, repository and backup were not modified.
The new firmware has passed host tests with mocked I/O, but requires real Arduino Verify, Upload and bench tests.

## Run
- Open SmartSafe_Integrated/SmartSafe_Integrated.ino in Arduino IDE.
- ESP32 Dev Module, actual COM port, ESP32 core 3.3.11, 4 MB flash/default partition.
- Libraries: Adafruit GFX 2.0.0, SSD1306 2.5.17, BusIO 1.17.4.
  PubSubClient 2.8.0 is included in src/PubSubClient.
- The local working folder retains the user's actual Secrets.h. The portable ZIP instead has empty Wi-Fi credentials, network code enabled, example PIN 1234.
- Serial Monitor 115200. Keep MPU stationary and tilt normal at power-up.
- Open dashboard/dashboard.html in Chrome with internet. MQTT status topic techquest2026/smartsafe/team-01/status, broker.hivemq.com:1883.
- Keep the erase-flash setting disabled; NVS persistent state is required for recovery. Before changing firmware versions, use a button to relock normally and check savedUnlocked=0.

## Demo timing vs normal timing
Config.h:
  constexpr bool DEMO_FAST_ALARM = true;
  constexpr uint32_t ALARM_MS = DEMO_FAST_ALARM ? 10000UL : 30000UL;
Both timing modes passed host checks. The current build is explicitly the 10-second demonstration mode requested by the user. Set DEMO_FAST_ALARM=false and recompile for the teammate's 30-second competition timing, unless the judges explicitly permit the shorter mode. Normal unlocked hold is 5 minutes; any button relocks sooner.

## Hardware (do not rewire)
| Component | ESP32 connection |
|---|---|
| OLED 0x3C and IMU 0x68 | GPIO21 SDA, GPIO22 SCL, 3.3 V, GND |
| MPU WHO_AM_I 0x70 | Accepted along with 0x68; accelerometer +/-4g; gyro +/-250 dps |
| Supervised LDR module | GPIO34 ADC1, existing resistor network. ADC on >=1800, off <=1600; normal uncovered 1000-1500, covered 1500-2500 |
| Tilt module | GPIO23 with INPUT_PULLUP; measured normal LOW, tilted HIGH |
| B1/B2/B3/B4 | GPIO32/33/25/27 to GND, active LOW |
| SG90 | Signal GPIO18, 50 Hz PWM, 1000/2000 us endpoints for commanded 0/90 deg, 5 V/VIN supply as bench-tested, common GND and existing 100 uF capacitor near servo |
| Piezo buzzer | GPIO26 via existing 470 ohm series resistor, separate PWM timer |

Keep test servo unjammed; command angle is NOT independent latch-position feedback.

## Integrated changes
- State persistence in the original per-team NVS namespace and legacy lockout key. Alarm state has priority over saved unlock.
- Normal unlock still requires correct PIN followed by a fresh LDR activation held for one second. Pre-covering the LDR cannot skip this.
- A remembered unlocked state is restored directly to the 90-degree command only after startup health checks and stationary IMU reference (~2.5 s under normal conditions). Servo initializes to lock first. Sensor faults or tamper prevent restoration.
- An alarm persists across reboot; a reboot restarts its full countdown.
- Wrong PIN x3, shock magnitude >1.85g, tilt, sustained motion, ADC rail fault, I2C/read failure, and system fault force the secure command. Buttons cannot cancel an alarm. The countdown extends if hardware is not clear at expiry.
- Retained known-good active-HIGH tilt, WHO_AM_I 0x70 compatibility, gyro/orientation motion detection, I2C health, fresh LDR authentication, Arduino core 3 PWM, servo endpoints, checked NVS writes, unique MQTT client ID, valid team MQTT/JSON fields and TLS verification for optional HTTP fallback.
- Dashboard and telemetry now show event. STATE_RESTORED_UNLOCKED is kept while offline until the code observes a successful local MQTT publish or HTTP response, then for 60 seconds. MQTT QoS0 publish success is not proof of subscriber acknowledgement.

## Quick judge demonstration (with approved fast timing)
1. Boot: expect serial ref=1, g approximately 1, mpu=1, oled=1, tiltRaw=LOW and servoCMD=0; wifi=1 and mqtt=1 when connected.
2. Correct PIN + fresh LDR cover, await physical SG90 movement to unlock. Leave the safe unlocked.
3. Power-cycle the ESP32. Keep sensors still. After initialization the safe restores 90 degrees and the dashboard/event log reports STATE_RESTORED_UNLOCKED.
4. Press any button to relock. Uncover the LDR before further authentication.
5. Enter an incorrect PIN three times. Expect ALARM_3_WRONG_PINS, servo command 0, wavering buzzer and 10-second OLED countdown (30 s in normal mode).
6. During the alarm, power-cycle once. Expect ALARM_RESTORED and a fresh full countdown. After clearing, wrong-attempt count resets.
7. Unlock again. Briefly tilt the switch and return it to normal. Expect ALARM_TILT, immediate lock command, alarm countdown and tamper telemetry.
8. Test shock by gently tapping the secured sensor board without damaging it or unplugging wiring; monitor g and shock. Above 1.85g measured magnitude yields ALARM_SHOCK. Slow motion can independently trigger ALARM_MOTION.
9. Test the wire-cut response by disconnecting a designated low-voltage SIGNAL jumper only (do not short supply rails), then restore. Expect ALARM_WIRE_CUT and persistent lock. Reconnect and wait for timer expiry. Measure actual response and make sure the safe physically closes.
10. Confirm dashboard event changes, tamper_alert, actual network reception and no brownouts.

## Validation limits
17 host logic tests passed at both 10 s and 30 s, including offline recovery, alarm precedence, shock threshold, five-minute relock, fault recovery, NVS failure and no stale LDR authentication.
Network-enabled source and actual PubSubClient header passed host syntax checks; dashboard JavaScript passed node --check.
Actual ESP32 compiler launch in the automation environment fails with Illegal System DLL Relocation (same earlier Windows issue). Use actual Arduino IDE to verify and upload. New features and exact physical fault timing have NOT yet been bench verified.
