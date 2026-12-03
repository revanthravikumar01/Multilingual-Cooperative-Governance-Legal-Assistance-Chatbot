# CIVI kiosk ESP32 (Phase 7)

Status 2026-12-01: **working end to end.** Kiosk buttons control the app; the Microphone button records a
question on the INMP441 and streams it to the backend over Wi-Fi; the answer appears in the app, which
speaks it on a Bluetooth speaker paired with the phone/laptop. Wiring: [WIRING.md](WIRING.md).

## Firmware (PlatformIO, this folder)

1. Copy `include/secrets.example.h` to `include/secrets.h` and fill in the Wi-Fi (2.4 GHz). Git ignores it.
2. **Put the board in download mode** (this board's automatic mode doesn't work): hold **BOOT**, press and
   release **EN**, release **BOOT**. Then:

   ```powershell
   ~\.platformio\penv\Scripts\pio.exe run -t upload --upload-port COM6
   ```

3. Tell it where the backend is (saved on the ESP32): open the Serial Monitor at **921600** baud and type

   ```
   server <laptop-wifi-ip>:8000
   status
   ```

Source: `src/main.cpp` (buttons, recording flow, LED, USB commands), `src/mic.cpp` (INMP441 over I2S,
16 kHz, offset removal), `src/backend.cpp` (button/status reports, chunked voice upload).

## Run the whole kiosk

1. Laptop: double-click `start_civi.cmd` (backend + speech service + web app).
2. App with the ESP32 in charge of the microphone and the app speaking:

   ```powershell
   flutter run --dart-define=CIVI_API_BASE_URL=http://<laptop-ip>:8000 --dart-define=CIVI_APP_AUDIO=false --dart-define=CIVI_APP_SPEAKER=true
   ```

   For a demo in Chrome (phone or laptop), no install: open the link shown in the "CIVI web app (phone link)"
   window (`start_civi.cmd` starts it; build once with
   `flutter build web --no-tree-shake-icons --dart-define=CIVI_APP_AUDIO=false --dart-define=CIVI_APP_SPEAKER=true`).
   The web app finds the backend by itself. If the laptop's address changed, type the `server <ip>:8000` line that
   window shows into the ESP32's serial monitor. **Tap/click the page once** (browsers block sound until then).
   Keep only **one** copy of the app open: copies with the same kiosk ID take each other's conversation.

## Lessons from testing (2026-12-01)

- Bluetooth audio from the ESP32 + Wi-Fi does not fit in this board's memory (crashes); hence the app plays.
- `WiFiClient::setTimeout` takes **milliseconds** on Arduino-ESP32 3.x.
- INMP441: data on the left slot; a shift of 16 (not 14) avoids clipping; a small DC offset is removed.
- Board's automatic download mode doesn't work: `board_upload.before_reset = no-reset` + manual BOOT/EN.

## Testing without the ESP32

`backend/app/scripts/fake_esp32.py` sends the same button presses, status reports and streamed recordings:

```powershell
cd backend
.\.venv\Scripts\python.exe -m app.scripts.fake_esp32 --wav C:\path\to\question.wav
```
