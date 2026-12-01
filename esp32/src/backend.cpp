#include "backend.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>


namespace backend {
namespace {

String g_host;
uint16_t g_port = 8000;
String g_kiosk;
WiFiClient g_voice;  // open upload while recording

String base() { return "http://" + g_host + ":" + String(g_port) + "/api/v1"; }

bool post_json(const String& path, const String& body) {
  if (WiFi.status() != WL_CONNECTED || g_host.isEmpty()) return false;
  HTTPClient http;
  http.setConnectTimeout(2000);
  http.setTimeout(3000);
  if (!http.begin(base() + path)) return false;
  http.addHeader("Content-Type", "application/json");
  int code = http.POST(body);
  http.end();
  return code >= 200 && code < 300;
}

bool write_chunk(const uint8_t* data, size_t len) {
  char size_line[12];
  snprintf(size_line, sizeof(size_line), "%X\r\n", (unsigned)len);
  return g_voice.print(size_line) > 0 && g_voice.write(data, len) == len && g_voice.print("\r\n") == 2;
}

void put_u32(uint8_t* p, uint32_t v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }
void put_u16(uint8_t* p, uint16_t v) { p[0] = v; p[1] = v >> 8; }

}  // namespace

void configure(const String& server, const String& kiosk_id) {
  int colon = server.lastIndexOf(':');
  g_host = colon > 0 ? server.substring(0, colon) : server;
  g_port = colon > 0 ? server.substring(colon + 1).toInt() : 8000;
  g_kiosk = kiosk_id;
}

String server() { return g_host.isEmpty() ? String("(not set)") : g_host + ":" + String(g_port); }

bool report_button(const char* button) {
  return post_json("/hardware/events", String("{\"kiosk_id\":\"") + g_kiosk + "\",\"button\":\"" + button + "\"}");
}

bool report_status(const char* status) {
  return post_json("/hardware/events", String("{\"kiosk_id\":\"") + g_kiosk + "\",\"status\":\"" + status + "\"}");
}

String kiosk_session() {
  if (WiFi.status() != WL_CONNECTED || g_host.isEmpty()) return "";
  HTTPClient http;
  http.setConnectTimeout(2000);
  http.setTimeout(3000);
  if (!http.begin(base() + "/kiosks/" + g_kiosk + "/session")) return "";
  String id;
  if (http.GET() == 200) {
    JsonDocument doc;
    if (!deserializeJson(doc, http.getString())) id = doc["session_id"].as<String>();
  }
  http.end();
  return id;
}

bool voice_begin(const String& session_id) {
  if (WiFi.status() != WL_CONNECTED || g_host.isEmpty()) return false;
  g_voice.setTimeout(5000);  // milliseconds (Stream::setTimeout)
  if (!g_voice.connect(g_host.c_str(), g_port, 3000)) return false;
  g_voice.print("POST /api/v1/voice/query HTTP/1.1\r\n");
  g_voice.print("Host: " + g_host + ":" + String(g_port) + "\r\n");
  g_voice.print("Content-Type: audio/wav\r\n");
  g_voice.print("X-Session-Id: " + session_id + "\r\n");
  g_voice.print("Transfer-Encoding: chunked\r\n");
  g_voice.print("Connection: close\r\n\r\n");
  // 44-byte WAV header. The length isn't known yet, so the sizes are 0xFFFFFFFF ("streaming");
  // the backend accepts that and uses the audio that actually arrives.
  uint8_t h[44];
  memcpy(h, "RIFF", 4); put_u32(h + 4, 0xFFFFFFFF); memcpy(h + 8, "WAVEfmt ", 8);
  put_u32(h + 16, 16); put_u16(h + 20, 1); put_u16(h + 22, 1);   // PCM, mono
  put_u32(h + 24, 16000); put_u32(h + 28, 32000);                  // rate, bytes per second
  put_u16(h + 32, 2); put_u16(h + 34, 16);                         // block align, bits
  memcpy(h + 36, "data", 4); put_u32(h + 40, 0xFFFFFFFF);
  return write_chunk(h, sizeof(h));
}

bool voice_write(const int16_t* samples, size_t count) {
  return g_voice.connected() && write_chunk((const uint8_t*)samples, count * sizeof(int16_t));
}

void voice_abort() { g_voice.stop(); }

VoiceResult voice_finish() {
  VoiceResult result;
  if (!g_voice.connected()) {
    result.error = "connection lost while sending";
    return result;
  }
  g_voice.print("0\r\n\r\n");  // end of the chunked upload
  // Recognising speech and asking Gemini can take ~30 s.
  g_voice.setTimeout(120000);  // milliseconds
  String status_line = g_voice.readStringUntil('\n');  // "HTTP/1.1 200 OK"
  int space = status_line.indexOf(' ');
  result.http_status = space > 0 ? status_line.substring(space + 1).toInt() : 0;
  if (!g_voice.find("\r\n\r\n")) {
    result.error = "no response";
    g_voice.stop();
    return result;
  }
  JsonDocument filter;
  filter["status"] = true;
  filter["transcript"] = true;
  filter["assistant_message_seq"] = true;
  filter["error"]["message"] = true;
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, g_voice, DeserializationOption::Filter(filter));
  g_voice.stop();
  if (err) {
    result.error = String("bad response: ") + err.c_str();
    return result;
  }
  result.status = doc["status"] | "";
  result.transcript = doc["transcript"] | "";
  result.answer_seq = doc["assistant_message_seq"] | 0;
  if (result.http_status != 200) result.error = doc["error"]["message"] | "server error";
  return result;
}

}  // namespace backend
