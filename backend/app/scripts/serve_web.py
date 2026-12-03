"""Serve the Flutter web build (build/web) for testing on this laptop, without browser caching.

  python -m app.scripts.serve_web                  (this laptop only: http://localhost:8080)
  python -m app.scripts.serve_web --host 0.0.0.0   (phones on the same Wi-Fi too; start_civi.cmd does this)

With --host 0.0.0.0 it prints the link to open on the phone. The web app finds the backend at the same
address (port 8000), so the build doesn't change when the laptop's Wi-Fi address does.

Python's plain http.server lets browsers keep old copies of main.dart.js, so after rebuilding the app
the browser kept running the old version (2026-12-01). This server tells the browser never to cache.
"""

import argparse
import functools
import socket
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

WEB_DIR = Path(__file__).resolve().parents[3] / "build" / "web"


class NoCacheHandler(SimpleHTTPRequestHandler):
    def end_headers(self):
        self.send_header("Cache-Control", "no-store, must-revalidate")
        self.send_header("Expires", "0")
        super().end_headers()


def wifi_address() -> str | None:
    """This laptop's address on the local network (the one phones and the ESP32 use)."""
    try:
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
            s.connect(("8.8.8.8", 80))  # UDP "connect" sends nothing; it only picks the outgoing network
            return s.getsockname()[0]
    except OSError:
        return None


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--port", type=int, default=8080)
    parser.add_argument("--host", default="127.0.0.1")
    args = parser.parse_args()
    if not (WEB_DIR / "index.html").exists():
        raise SystemExit(f"No web build in {WEB_DIR}. Run: flutter build web")
    handler = functools.partial(NoCacheHandler, directory=str(WEB_DIR))
    print(f"Serving {WEB_DIR} (no caching)")
    print(f"  This laptop:  http://localhost:{args.port}")
    ip = wifi_address() if args.host == "0.0.0.0" else None
    if ip:
        print(f"  Phone (same Wi-Fi), open in Chrome:  http://{ip}:{args.port}")
        print(f"  ESP32, if this address changed, type in its serial monitor:  server {ip}:8000")
    ThreadingHTTPServer((args.host, args.port), handler).serve_forever()


if __name__ == "__main__":
    main()
