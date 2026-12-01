# CIVI kiosk wiring plan — ESP32 DevKit V1 (30-pin, ESP32-WROOM-32)

This is the plan the firmware will be written for. Wire it exactly like this (or tell us before changing a
pin), then test one part at a time: **speaker → microphone → buttons**.

Unplug the USB cable while you wire. Double-check 3V3 vs VIN before powering on: the microphone must get
**3.3 V**, never 5 V.

## 1. Microphone — INMP441 (I2S input)

| INMP441 pin | ESP32 pin | Note |
|---|---|---|
| VDD | **3V3** | 3.3 V only |
| GND | **GND** | |
| L/R | **GND** | selects the left channel (what the firmware reads) |
| SCK | **D26** (GPIO 26) | bit clock |
| WS | **D25** (GPIO 25) | word select |
| SD | **D33** (GPIO 33) | audio data into the ESP32 |

## 2. Speaker — played by the app (no wires to the ESP32)

Final setup (2026-12-01): spoken answers are played by the **app**, on a Bluetooth speaker (JBL Go 3, CMF
Buds 2a, ...) **paired with the phone or laptop showing the app**. The ESP32 has no speaker.

Why: playing Bluetooth audio from the ESP32 worked on its own, but together with Wi-Fi it left only
11–22 KB of memory and the board crashed three times in one test. Without Bluetooth it has ~200 KB free.
GPIO 27, 14 and 13 (first planned for a MAX98357A amplifier) are free.

## 3. Six buttons (push buttons to GND)

Each button: **one leg to the ESP32 pin, the other leg to GND**. No resistors needed (the firmware turns on the
ESP32's internal pull-up resistors). Order and names follow the handover's six-button arrangement.

| Button | ESP32 pin |
|---|---|
| 1. Language Selector | **D23** (GPIO 23) |
| 2. Confirm | **D22** (GPIO 22) |
| 3. Back | **D21** (GPIO 21) |
| 4. Repeat Voice | **D19** (GPIO 19) |
| 5. Microphone | **D18** (GPIO 18) |
| 6. Visually Challenged | **D4** (GPIO 4) |

All six are on the same side of the board (the side with **3V3** at the end). The microphone pins are on the
other side (the side with **VIN**). **Tested 2026-12-01: all six buttons are detected.**

## 4. Status light

The board's built-in blue LED (**D2**, GPIO 2) shows the state; no wiring needed:
steady = recording, slow blink = answering, quick flicker = error, fast blink = no Wi-Fi,
short blink every 3 s = ready.

## Pins deliberately not used

| Pins | Why |
|---|---|
| D12, D15, D5, D2 (as input) | "strapping" pins: wrong level at power-on stops the board from booting |
| TX0, RX0 | USB serial (uploading the firmware and the Serial Monitor) |
| D34, D35, VP (36), VN (39) | input-only and without pull-up resistors (buttons would need extra resistors) |
| TX2, RX2 (16, 17) | kept free (not needed) |

## Power

- USB from the laptop powers the ESP32 and the microphone (3V3).
- All GND pins must be connected together (ESP32, microphone, buttons).

## Summary

```
                 ESP32 DevKit V1 (30-pin)
   INMP441 SD  -> D33        D23 <- Language
   INMP441 WS  -> D25        D22 <- Confirm
   INMP441 SCK -> D26        D21 <- Back
                             D19 <- Repeat Voice
   (speaker: via the app)    D18 <- Microphone
                             D4  <- Visually Challenged
                             3V3 -> INMP441 VDD
   all GND     -- GND        GND -- all GND, INMP441 L/R, buttons' other legs
```
