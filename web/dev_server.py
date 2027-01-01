#!/usr/bin/env python3
"""Local dev server for Stylophone Web UI (mocks ESP32 API + Control Lock endpoints)."""
import json
import secrets
import threading
import time
from http.server import ThreadingHTTPServer, BaseHTTPRequestHandler
from pathlib import Path
from urllib.parse import urlparse, parse_qs

WEB_DIR = Path(__file__).resolve().parent
HTML_PATH = WEB_DIR / "index.html"
CSS_PATH = WEB_DIR / "style.css"
JS_PATH = WEB_DIR / "app.js"
LOCK = threading.Lock()

STATE = {
    "engine": "stylo",
    "octave": 0,
    "wave": 0,
    "vibrato": 25,
    "reverb": 30,
    "bpm": 120,
    "trPlay": 0,
    "ledMode": "blink",
    "audioReady": True,
    "audioCpu": 18.0,
    "compGr": 0.0,
    "wifiConnected": True,
    "wifiSsid": "LocalDev-WiFi",
    "wifiIp": "127.0.0.1",
    "mdns": "http://stylophone.local",
}

AUTH = {
    "ownerToken": "",
    "masterPin": "1972",
    "pairingUntil": 0.0,
    "pinFailCount": 0,
    "pinLockUntil": 0.0,
}


def parse_scalar(val: str):
    try:
        return int(val)
    except ValueError:
        pass
    try:
        f = float(val)
        return f if (f == f and abs(f) != float("inf")) else val
    except ValueError:
        return val


def is_pairing_active() -> bool:
    return time.monotonic() < AUTH["pairingUntil"]


def pairing_left() -> int:
    rem = AUTH["pairingUntil"] - time.monotonic()
    return max(0, int(rem + 0.999)) if rem > 0 else 0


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

    def _read_form(self) -> dict:
        qs = parse_qs(urlparse(self.path).query)
        try:
            length = int(self.headers.get("Content-Length", "0") or "0")
        except ValueError:
            length = 0
        if length > 0:
            raw = self.rfile.read(min(length, 16384)).decode("utf-8", errors="ignore")
            for k, v in parse_qs(raw).items():
                qs[k] = v
        return {k: v[0] for k, v in qs.items() if v}

    def _is_owner(self) -> bool:
        tok = (self.headers.get("X-Stylo-Token") or "").strip()
        if not tok:
            qs = parse_qs(urlparse(self.path).query)
            tok = (qs.get("token", [""])[0]).strip()
        with LOCK:
            owner_tok = AUTH["ownerToken"]
        return bool(owner_tok) and secrets.compare_digest(tok, owner_tok)

    def _require_owner(self) -> bool:
        if self._is_owner():
            return True
        self._send(403, "application/json", b'{"ok":false,"error":"guest_mode"}')
        return False

    def do_GET(self):
        p = urlparse(self.path).path
        if p in ("/", "/index.html"):
            self._send(200, "text/html; charset=utf-8", HTML_PATH.read_bytes())
        elif p == "/style.css" and CSS_PATH.exists():
            self._send(200, "text/css; charset=utf-8", CSS_PATH.read_bytes())
        elif p == "/app.js" and JS_PATH.exists():
            self._send(200, "application/javascript; charset=utf-8", JS_PATH.read_bytes())
        elif p == "/api/state":
            owner = self._is_owner()
            with LOCK:
                payload = dict(STATE)
                payload["isOwner"] = owner
                payload["hasOwner"] = bool(AUTH["ownerToken"])
                payload["pairing"] = is_pairing_active()
                payload["pairingLeft"] = pairing_left()
            if not owner:
                payload["wifiSsid"] = ""
            self._send(200, "application/json", json.dumps(payload).encode())
        elif p == "/api/wifi/scan":
            if not self._require_owner():
                return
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
        if parsed.path == "/api/auth/claim":
            args = self._read_form()
            mode = args.get("mode", "")
            pin = args.get("pin", "").strip()
            now = time.monotonic()
            with LOCK:
                if mode == "pair":
                    if not is_pairing_active():
                        self._send(403, "application/json", b'{"ok":false,"error":"pairing_closed"}')
                        return
                elif pin:
                    if now < AUTH["pinLockUntil"]:
                        wait = max(1, int(AUTH["pinLockUntil"] - now + 0.999))
                        self._send(429, "application/json", json.dumps({"ok": False, "error": "locked", "retryAfter": wait}).encode())
                        return
                    if not secrets.compare_digest(pin, AUTH["masterPin"]):
                        AUTH["pinFailCount"] += 1
                        if AUTH["pinFailCount"] >= 5:
                            AUTH["pinLockUntil"] = now + 15.0
                            AUTH["pinFailCount"] = 0
                            self._send(429, "application/json", b'{"ok":false,"error":"locked","retryAfter":15}')
                        else:
                            self._send(403, "application/json", b'{"ok":false,"error":"bad_pin"}')
                        return
                    AUTH["pinFailCount"] = 0
                    AUTH["pinLockUntil"] = 0.0
                else:
                    self._send(400, "application/json", b'{"ok":false,"error":"missing_auth"}')
                    return
                tok = secrets.token_hex(16)
                AUTH["ownerToken"] = tok
                AUTH["pairingUntil"] = 0.0
            print(f"[MOCK ESP32] /api/auth/claim OK (mode={mode or 'pin'})", flush=True)
            self._send(200, "application/json", json.dumps({"ok": True, "token": tok}).encode())
        elif parsed.path == "/api/auth/release":
            if not self._require_owner():
                return
            with LOCK:
                AUTH["ownerToken"] = ""
            print("[MOCK ESP32] /api/auth/release -> tous invités", flush=True)
            self._send(200, "application/json", b'{"ok":true}')
        elif parsed.path == "/api/auth/pin":
            if not self._require_owner():
                return
            args = self._read_form()
            new_pin = args.get("pin", "").strip()
            if not (4 <= len(new_pin) <= 8 and new_pin.isdigit()):
                self._send(400, "application/json", b'{"ok":false,"error":"pin_invalid"}')
                return
            with LOCK:
                AUTH["masterPin"] = new_pin
            print("[MOCK ESP32] /api/auth/pin mis à jour", flush=True)
            self._send(200, "application/json", b'{"ok":true}')
        elif parsed.path == "/api/set":
            if not self._require_owner():
                return
            args = self._read_form()
            with LOCK:
                for k, v in args.items():
                    STATE[k] = parse_scalar(v)
            print("[MOCK ESP32] /api/set", args, flush=True)
            self._send(200, "text/plain", b"OK")
        elif parsed.path in ("/api/tb", "/api/tr"):
            if not self._require_owner():
                return
            args = self._read_form()
            preview = str(args)[:80]
            print(f"[MOCK ESP32] {parsed.path}", preview, flush=True)
            self._send(200, "text/plain", b"OK")
        elif parsed.path in ("/api/wifi/save", "/api/wifi/forget"):
            if not self._require_owner():
                return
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
    print(f"Stylophone Web UI dev server -> http://localhost:{port}/ (PIN maître démo: {AUTH['masterPin']})", flush=True)
    DevServer(("0.0.0.0", port), Handler).serve_forever()
