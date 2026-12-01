// Talking to the CIVI backend over Wi-Fi (see backend/API_CONTRACT.md, "Voice" and "Hardware buttons").
#pragma once

#include <Arduino.h>

namespace backend {

void configure(const String& server, const String& kiosk_id);  // server = "192.168.1.20:8000"
String server();

// POST /hardware/events — the app follows the kiosk's buttons and shows the ESP32's status.
bool report_button(const char* button);
bool report_status(const char* status);  // recording | processing | speaking | idle

// GET /kiosks/{id}/session — the conversation the app has open (empty if none).
String kiosk_session();

// POST /voice/query, streamed while recording (chunked; WAV header with unknown length).
struct VoiceResult {
  int http_status = 0;
  String status;      // answered | insufficient_evidence | out_of_scope | stt_failed
  String transcript;
  int answer_seq = 0;
  String error;
};
bool voice_begin(const String& session_id);
bool voice_write(const int16_t* samples, size_t count);
VoiceResult voice_finish();
void voice_abort();

}  // namespace backend
