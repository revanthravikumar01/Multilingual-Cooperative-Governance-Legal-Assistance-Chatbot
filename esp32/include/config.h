// CIVI kiosk settings and pin plan. Pins follow esp32/WIRING.md — change both together.
#pragma once

// ---------- Speaker ----------
// Spoken answers are played by the app on a Bluetooth speaker paired with the phone/laptop (the ESP32
// can't run Bluetooth audio and Wi-Fi together: not enough memory). The test firmware that played
// through Bluetooth from the ESP32 is in git history (2026-12-01).

// ---------- Backend ----------
// The kiosk's ID: must match the app's CIVI_KIOSK_ID (default kiosk-1).
#define CIVI_KIOSK_ID "kiosk-1"
// Default backend address ("ip:port"). Usually set over USB instead: type "server 192.168.1.20:8000"
// in the Serial Monitor (saved on the ESP32), because the laptop's address changes between networks.
#define CIVI_DEFAULT_SERVER ""

// ---------- Microphone: INMP441 (I2S input) ----------
#define PIN_MIC_SCK 26
#define PIN_MIC_WS 25
#define PIN_MIC_SD 33

// ---------- Buttons (other leg to GND; internal pull-ups) ----------
#define PIN_BTN_LANGUAGE 23
#define PIN_BTN_CONFIRM 22
#define PIN_BTN_BACK 21
#define PIN_BTN_REPEAT 19
#define PIN_BTN_MIC 18
#define PIN_BTN_ACCESSIBILITY 4

// ---------- Status light (built-in blue LED) ----------
#define PIN_LED 2
