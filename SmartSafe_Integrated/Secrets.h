#pragma once
// Start offline to validate the physical safe. Set to 1 after confirming local tests
// and entering your own Wi-Fi hotspot name/password locally. Do not share real secrets.
#define ENABLE_NETWORK 1
#define WIFI_SSID "AdelRaef"
#define WIFI_PASS "adool2004"
// Demonstration PIN; choose a new four-digit PIN using digits 1-4 for actual use.
#define SAFE_PIN "1234"
// For HTTPS fallback only: paste the organizer endpoint's verified PEM root CA.
// If empty, the firmware uses MQTT only rather than skipping certificate checks.
#define HTTP_ROOT_CA ""
