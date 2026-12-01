"""Serve the Flutter web build (build/web) for testing on this laptop, without browser caching.

  python -m app.scripts.serve_web            (from the backend folder; then open http://localhost:8080)

Python's plain http.server lets browsers keep old copies of main.dart.js, so after rebuilding the app
the browser kept running the old version (2026-12-01). This server tells the browser never to cache.
"""

import argparse
import functools
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

WEB_DIR = Path(__file__).resolve().parents[3] / "build" / "web"


class NoCacheHandler(SimpleHTTPRequestHandler):
    def end_headers(self):
        self.send_header("Cache-Control", "no-store, must-revalidate")
        self.send_header("Expires", "0")
        super().end_headers()


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--port", type=int, default=8080)
    parser.add_argument("--host", default="127.0.0.1")
    args = parser.parse_args()
    if not (WEB_DIR / "index.html").exists():
        raise SystemExit(f"No web build in {WEB_DIR}. Run: flutter build web")
    handler = functools.partial(NoCacheHandler, directory=str(WEB_DIR))
    print(f"Serving {WEB_DIR} at http://{'localhost' if args.host == '127.0.0.1' else args.host}:{args.port} (no caching)")
    ThreadingHTTPServer((args.host, args.port), handler).serve_forever()


if __name__ == "__main__":
    main()
