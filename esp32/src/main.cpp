// CIVI kiosk firmware — ESP32 DevKit V1 (Phase 7).
//
// The ESP32 owns the kiosk's microphone and six buttons and talks to the backend over Wi-Fi
// (Decision 34). Spoken answers are played by the app, on a Bluetooth speaker paired with the
// phone/laptop showing it: Bluetooth audio + Wi-Fi together don't fit in this ESP32's memory
// (tested 2026-12-01: 3 out-of-memory crashes in one test). Run the app with
//   --dart-define=CIVI_APP_AUDIO=false --dart-define=CIVI_APP_SPEAKER=true
//
//   Microphone  1st press: record. 2nd press: send; the question and answer appear in the app,
//               which also speaks the answer. Recording stops by itself after 60 s (Decision 20).
//   Repeat, Confirm, Language, Back, Visually Challenged: reported to the backend; the app acts on them
//               (Repeat/Confirm speak the answer again / in full, Decision 24).
// Every press is reported (POST /hardware/events), and so is what the ESP32 is doing
// (recording / processing / idle), so the app can show it.
//
// Blue LED: fast blink = no Wi-Fi; steady = recording; slow blink = answering;
//           quick flicker = something went wrong; short blink every 3 s = ready.
//
// Settings over USB (Serial Monitor, 921600 baud), saved on the ESP32:
//   server 192.168.1.20:8000    the laptop running the backend
//   status                      shows Wi-Fi and server
// Wi-Fi name and password: include/secrets.h (not in git; copy secrets.example.h).
//
// Reference behaviour: backend/app/scripts/fake_esp32.py.

#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>

#include "backend.h"
#include "config.h"
#include "mic.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#error "Missing include/secrets.h: copy include/secrets.example.h to include/secrets.h and fill in your Wi-Fi"
#endif

namespace {

Preferences prefs;

struct Button {
  uint8_t pin;
  const char* id;  // name used by the backend
  bool was_down;
};
Button buttons[] = {
    {PIN_BTN_LANGUAGE, "language", false},
    {PIN_BTN_CONFIRM, "confirm", false},
    {PIN_BTN_BACK, "back", false},
    {PIN_BTN_REPEAT, "repeat", false},
    {PIN_BTN_MIC, "mic", false},
    {PIN_BTN_ACCESSIBILITY, "accessibility", false},
};

enum class State { Idle, Recording, Processing };
State g_state = State::Idle;

constexpr uint32_t kMaxRecordMs = 60000;  // Decision 20
uint32_t g_record_started = 0;
uint32_t g_error_until = 0;  // LED flickers until then

void show_error() { g_error_until = millis() + 1500; }

bool pressed(Button& b) {
  bool down = digitalRead(b.pin) == LOW;
  bool edge = down && !b.was_down;
  b.was_down = down;
  if (!edge) return false;
  delay(30);  // debounce
  return digitalRead(b.pin) == LOW;
}

void set_state(State s, const char* status) {
  g_state = s;
  backend::report_status(status);
}

void update_led() {
  uint32_t now = millis();
  bool on;
  if (now < g_error_until) {
    on = (now / 60) % 2;  // quick flicker: error
  } else if (WiFi.status() != WL_CONNECTED) {
    on = (now / 100) % 2;  // fast blink: no Wi-Fi
  } else if (g_state == State::Recording) {
    on = true;  // steady: recording
  } else if (g_state == State::Processing) {
    on = (now / 400) % 2;  // slow blink: answering
  } else {
    on = (now % 3000) < 60;  // short blink every 3 s: ready
  }
  digitalWrite(PIN_LED, on);
}

// ---------- recording ----------

void start_recording() {
  String session = backend::kiosk_session();
  if (session.isEmpty()) {
    Serial.println("No conversation open: open the chat screen in the app first.");
    show_error();
    return;
  }
  mic::start();
  if (!backend::voice_begin(session)) {
    Serial.printf("Could not start the upload to %s (free memory %u bytes)\n", backend::server().c_str(),
                  (unsigned)ESP.getFreeHeap());
    backend::voice_abort();
    show_error();
    return;
  }
  g_record_started = millis();
  set_state(State::Recording, "recording");
  Serial.println("Recording... press Microphone again to send.");
}

void send_recording() {
  g_state = State::Processing;
  update_led();
  backend::report_status("processing");
  Serial.println("Sending... (recognising and answering can take ~30 s)");
  uint32_t t = millis();
  backend::VoiceResult r = backend::voice_finish();
  Serial.printf("Answer in %.1f s: HTTP %d, %s, heard \"%s\"\n", (millis() - t) / 1000.0f, r.http_status,
                r.status.c_str(), r.transcript.c_str());
  if (!r.error.isEmpty() || r.answer_seq <= 0) {
    Serial.printf("Voice question failed: %s\n", r.error.c_str());
    show_error();
  }
  // The app shows the answer and speaks it (also a "please repeat" prompt, Decision 17).
  set_state(State::Idle, "idle");
}

// ---------- settings over USB ----------

void print_status() {
  Serial.printf("Wi-Fi: %s  IP %s\n", WiFi.status() == WL_CONNECTED ? "connected" : "NOT connected",
                WiFi.localIP().toString().c_str());
  Serial.printf("Server: %s  Kiosk: %s  Free memory: %u bytes\n", backend::server().c_str(), CIVI_KIOSK_ID,
                (unsigned)ESP.getFreeHeap());
}

void handle_serial() {
  static String line;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c != '\n') {
      if (line.length() < 100) line += c;
      continue;
    }
    line.trim();
    if (line.startsWith("server")) {
      String s = line.substring(6);
      s.trim();
      prefs.putString("server", s);
      backend::configure(s, CIVI_KIOSK_ID);
      Serial.printf("Saved server %s\n", backend::server().c_str());
    } else if (line == "status") {
      print_status();
    } else if (line.length() > 0) {
      Serial.println("Commands: server <ip:port> | status");
    }
    line = "";
  }
}

}  // namespace

void setup() {
  Serial.setTxBufferSize(1024);
  Serial.begin(921600);
  delay(300);
  Serial.println("\n=== CIVI kiosk ===");
  pinMode(PIN_LED, OUTPUT);
  for (auto& b : buttons) pinMode(b.pin, INPUT_PULLUP);

  prefs.begin("civi", false);
  backend::configure(prefs.getString("server", CIVI_DEFAULT_SERVER), CIVI_KIOSK_ID);

  Serial.println(mic::begin() ? "Microphone ready." : "Microphone FAILED: check the INMP441 wiring.");

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.printf("Connecting to Wi-Fi \"%s\"...\n", WIFI_SSID);
  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) delay(250);
  print_status();
  Serial.println("Commands: server <ip:port> | status");
}

void loop() {
  handle_serial();
  update_led();

  if (g_state == State::Recording) {
    int16_t block[mic::kBlock];
    int n = mic::read(block);
    if (n > 0 && !backend::voice_write(block, n)) {
      Serial.println("Upload interrupted (Wi-Fi?).");
      backend::voice_abort();
      show_error();
      set_state(State::Idle, "idle");
      return;
    }
    for (auto& b : buttons) {
      if (b.pin == PIN_BTN_MIC && pressed(b)) {
        Serial.println("Button: mic");
        backend::report_button("mic");
        send_recording();
        return;
      }
    }
    if (millis() - g_record_started > kMaxRecordMs) {
      Serial.println("60 seconds reached: sending.");
      send_recording();
    }
    return;  // other buttons wait until the recording is sent
  }

  for (auto& b : buttons) {
    if (!pressed(b)) continue;
    Serial.printf("Button: %s\n", b.id);
    backend::report_button(b.id);
    if (b.pin == PIN_BTN_MIC) start_recording();
  }
  delay(5);
}
