#!/usr/bin/env python3
"""Sync web/index.html -> include/web_ui.h (PROGMEM) before PlatformIO builds."""
from pathlib import Path

if "__file__" in globals():
    ROOT = Path(__file__).resolve().parent.parent
else:
    Import("env")  # type: ignore[name-defined]
    ROOT = Path(env.subst("$PROJECT_DIR"))  # type: ignore[name-defined]
SRC_HTML = ROOT / "web" / "index.html"
DST_HDR = ROOT / "include" / "web_ui.h"
DST_PAGES = ROOT / "docs" / "studio.html"


def sync() -> None:
    if not SRC_HTML.exists():
        print(f"[sync_web_ui] {SRC_HTML} not found, skipping.")
        return
    html = SRC_HTML.read_text(encoding="utf-8")
    if ")rawliteral" in html:
        raise ValueError("web/index.html must not contain ')rawliteral'")
    header = (
        "#pragma once\n"
        "// AUTO-GENERATED from web/index.html by scripts/sync_web_ui.py — do not edit directly.\n"
        "#include <pgmspace.h>\n\n"
        'const char WEB_UI_HTML[] PROGMEM = R"rawliteral(\n'
        f"{html}\n"
        ')rawliteral";\n'
    )
    if not (DST_HDR.exists() and DST_HDR.read_text(encoding="utf-8") == header):
        DST_HDR.write_text(header, encoding="utf-8")
        print(f"[sync_web_ui] Updated {DST_HDR.name} ({len(html)} bytes)")
    if DST_PAGES.parent.exists() and not (DST_PAGES.exists() and DST_PAGES.read_text(encoding="utf-8") == html):
        DST_PAGES.write_text(html, encoding="utf-8")
        print(f"[sync_web_ui] Updated docs/{DST_PAGES.name} ({len(html)} bytes)")


# Works both when run directly and as a PlatformIO pre-script
sync()
