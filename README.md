# Smart IoT Multi-Factor Safe Lock — QT 001 (ESP32 / PlatformIO)

Team code and team id are set in `include/Config.h` (`TEAM_CODE`, `TEAM_TOPIC_ID`, `TEAM_HTTP_ID`).

## Dashboard
Open `dashboard/dashboard.html` in a browser (needs internet). It subscribes to the status topic over MQTT WebSockets (wss://broker.hivemq.com:8884/mqtt, not verified by the author). Change the topic box if your team id differs.

## Build
1. `cp include/Secrets.h.example include/Secrets.h` and set `WIFI_SSID`, `WIFI_PASS`, `SAFE_PIN`.
2. `pio run -t upload` then `pio device monitor`.

## Wiring (fixed, see include/PinConfig.h)
OLED+MPU6050: SDA 21 / SCL 22 | LDR 34 | Servo 18 | Buzzer 26 | Buttons 32, 33, 25, 27 | Tilt 23
Servo: power from the 5V/VIN pin, not 3V3; common GND; 470 uF across servo supply.
Buttons/tilt use INPUT_PULLUP and active LOW (`BTN_ACTIVE_LEVEL`, `TILT_ACTIVE_LEVEL` in Config.h).

## Unlock sequence
1. Enter the PIN with the buttons: 32=1, 33=2, 25=3, 27=4 (4 digits, shown masked).
2. Correct PIN -> LDR must stay past the threshold for 1 s (hysteresis + 8-sample average).
3. Both pass -> servo 0 -> 90 deg. Any button (or 30 s) relocks.
3 wrong PINs, or any tamper, -> persistent lockout (60 s timer, flag stored in NVS, restarts after reboot).

## Faults (all force servo to 0 deg immediately, loop buzzer, report tamper_alert=true)
- MPU6050 or OLED missing on I2C (probed per address every 100 ms, 2 misses -> ~200-250 ms)
- LDR raw < 10 or > 4085 for 3 samples (~30 ms)
- Tilt switch or MPU6050 motion = tamper. Wi-Fi/MQTT loss is NOT a tamper (NETWORK_DEGRADED, safe keeps working locally).

## Calibrate before use (watch the 1 Hz serial line)
- `ENV_THRESHOLD`, `ENV_HYST`, `ENV_ACTIVE_HIGH` for your LDR divider.
- `TILT_ACTIVE_LEVEL`: tilt the board and check `tilt=` in serial.
- `MPU_ACCEL_DELTA_G`, `MPU_GYRO_DPS` for tamper sensitivity.

## Telemetry
MQTT `techquest2026/smartsafe/team-01/status` (broker.hivemq.com:1883); if MQTT is down, HTTP POST to the portal.
Core fields: safe_state, tamper_alert, failed_attempts, ambient_sensor_value, servo_angle.

## To verify with organizers
- Team id format: topic uses `TEAM_TOPIC_ID "01"`, HTTP uses `TEAM_HTTP_ID "1"` (Config.h).
- MQTT client ID is `techquest-vault-994`; if other teams use the same ID on the public broker you will disconnect each other.
- NVS namespace is `tq001-safe` (rulebook value only appears in a conflicting autograder line).
- HTTPS: with empty `HTTP_ROOT_CA` the certificate is NOT checked. Paste the portal's root CA into Secrets.h.

## Limits
- No servo position feedback: 0 deg is a command, not proof the latch moved.
- Not yet compiled or bench-tested by the author of this package.

## Power-loss recovery and alarm (NVS)
Saved in NVS on every change: safe state (locked/unlocked), failed attempts, alarm flag.
- Reboot while UNLOCKED: servo goes straight back to 90 deg, state UNLOCKED, telemetry carries `"event":"STATE_RESTORED_UNLOCKED"` for 60 s (published as soon as Wi-Fi/MQTT are up).
- Reboot during an alarm: TAMPER_ALARM is restored from NVS and a fresh 30 s alarm starts (no clock survives power loss), so cutting power cannot skip the lock.
- Alarm (30 s) triggers: 3 consecutive wrong PINs, shock > 1.85 g (MPU6050 at +-4 g), MPU6050/OLED I2C loss or LDR line fault (< 500 ms), tilt switch.
- During the alarm: servo 0 deg, buttons ignored, wavering buzzer, `tamper_alert:true`, event = ALARM_3_WRONG_PINS / ALARM_SHOCK / ALARM_WIRE_CUT / ALARM_TILT / ALARM_RESTORED.
- After 30 s the alarm ends only if no tamper/fault is still active (otherwise it extends); then failed attempts reset and the safe returns to LOCKED.
- Auto-relock while unlocked is 5 minutes (`UNLOCK_HOLD_MS`) so the unplug test can happen while still UNLOCKED.
