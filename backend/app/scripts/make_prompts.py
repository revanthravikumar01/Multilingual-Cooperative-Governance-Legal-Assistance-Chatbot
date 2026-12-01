"""Record the app's fixed spoken prompts (language names, accessibility instructions) as WAV files.

  python -m app.scripts.make_prompts            (all prompts)
  python -m app.scripts.make_prompts lang_ta    (only some)

Needs the speech service (port 8001) running. The files go to assets/audio/prompts/ in the Flutter
app, which plays them instantly instead of waiting ~4 s for Tamil speech each time. Run this again
after changing a text below (or the Tamil voice), then rebuild the app.
"""

import sys
from pathlib import Path

import httpx

SPEECH_URL = "http://127.0.0.1:8001"
OUT_DIR = Path(__file__).resolve().parents[3] / "assets" / "audio" / "prompts"

# name -> (language, text). Tamil texts spell "CIVI" in Tamil letters: the Tamil voice can't read English.
PROMPTS: dict[str, tuple[str, str]] = {
    # Language screen: said when that language is highlighted.
    "lang_en": ("en", "English"),
    "lang_ta": ("ta", "தமிழ்."),
    # Accessibility screen: said when the screen opens.
    "access_en": (
        "en",
        "If you are visually challenged, press the Visually Challenged button. "
        "Otherwise, press Confirm to continue.",
    ),
    "access_ta": (
        "ta",
        "பார்வைக் குறைபாடு உள்ளவர் என்றால், பார்வைக் குறைபாடு பொத்தானை அழுத்தவும். "
        "இல்லையெனில், தொடர உறுதி செய் பொத்தானை அழுத்தவும்.",
    ),
    # Said when the Visually Challenged button is pressed.
    "vc_on_en": ("en", "Visually Challenged Mode activated. Welcome to CIVI."),
    "vc_on_ta": (
        "ta",
        "பார்வைக் குறைபாடு உள்ளவர்களுக்கான பயன்முறை செயல்படுத்தப்பட்டது. சிவிக்கு வரவேற்கிறோம்.",
    ),
}


def main() -> None:
    names = sys.argv[1:] or list(PROMPTS)
    unknown = [n for n in names if n not in PROMPTS]
    if unknown:
        sys.exit(f"Unknown prompt(s): {', '.join(unknown)}. Known: {', '.join(PROMPTS)}")
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    with httpx.Client(timeout=180) as http:
        for name in names:
            language, text = PROMPTS[name]
            response = http.post(f"{SPEECH_URL}/tts", json={"text": text, "language": language})
            if response.status_code != 200:
                sys.exit(f"{name}: speech service HTTP {response.status_code}: {response.text[:300]}")
            path = OUT_DIR / f"{name}.wav"
            path.write_bytes(response.content)
            print(f"{name}: {len(response.content) // 1024} KB -> {path}")


if __name__ == "__main__":
    main()
