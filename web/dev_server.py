#!/usr/bin/env python3
"""Local dev server for Stylophone Web UI (mocks ESP32 API endpoints)."""
import json
from http.server import ThreadingHTTPServer, BaseHTTPRequestHandler
from pathlib import Path
from urllib.parse import urlparse, parse_qs

HTML_PATH = Path(__file__).resolve().parent / "index.html"

STATE = {
    "octave": 0,
    "wave": 0,
    "vibrato": 25,
    "reverb": 30,
    "bpm": 120,
    "trPlay": 0,
    "ledMode": "blink",
    "wifiConnected": True,
    "wifiSsid": "LocalDev-WiFi",
    "wifiIp": "127.0.0.1",
    "mdns": "http://stylophone.local",
}


class Handler(BaseHTTPRequestHandler):
    def _send(self, code: int, ctype: str, body: bytes):
        try:
            self.send_response(code)
            self.send_header("Content-Type", ctype)
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Connection", "close")
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(body)
        except (BrokenPipeError, ConnectionResetError):
            pass

    def do_GET(self):
        p = urlparse(self.path).path
        if p in ("/", "/index.html"):
            self._send(200, "text/html; charset=utf-8", HTML_PATH.read_bytes())
        elif p == "/api/state":
            self._send(200, "application/json", json.dumps(STATE).encode())
        elif p == "/api/wifi/scan":
            mock = [
                {"ssid": "Maison-WiFi", "rssi": -48},
                {"ssid": "Atelier-2.4G", "rssi": -64},
                {"ssid": "Voisin-Box", "rssi": -81},
            ]
            self._send(200, "application/json", json.dumps(mock).encode())
        else:
            self._send(404, "text/plain", b"Not found")

    def do_POST(self):
        parsed = urlparse(self.path)
        if parsed.path == "/api/set":
            qs = parse_qs(parsed.query)
            for k, vals in qs.items():
                v = vals[0]
                STATE[k] = int(v) if v.lstrip("-").isdigit() else v
            print("[MOCK ESP32] /api/set", {k: v[0] for k, v in qs.items()}, flush=True)
            self._send(200, "text/plain", b"OK")
        elif parsed.path in ("/api/wifi/save", "/api/wifi/forget"):
            self._send(200, "text/plain", b"OK")
        else:
            self._send(404, "text/plain", b"Not found")

    def log_message(self, fmt, *args):
        pass  # Keep console clean


class DevServer(ThreadingHTTPServer):
    daemon_threads = True
    allow_reuse_address = True


if __name__ == "__main__":
    port = 8080
    print(f"Stylophone Web UI dev server -> http://localhost:{port}/", flush=True)
    DevServer(("0.0.0.0", port), Handler).serve_forever()
