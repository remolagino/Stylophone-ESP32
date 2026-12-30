#!/usr/bin/env python3
"""Sync web/index.html -> include/web_ui.h (gzip PROGMEM) + docs/studio.html before PlatformIO builds."""
import gzip
from pathlib import Path

if "__file__" in globals():
    ROOT = Path(__file__).resolve().parent.parent
else:
    Import("env")  # type: ignore[name-defined]
    ROOT = Path(env.subst("$PROJECT_DIR"))  # type: ignore[name-defined]

SRC_HTML = ROOT / "web" / "index.html"
DST_HDR = ROOT / "include" / "web_ui.h"
DST_PAGES = ROOT / "docs" / "studio.html"


def format_c_array(data: bytes, per_line: int = 16) -> str:
    lines = []
    for i in range(0, len(data), per_line):
        chunk = data[i:i + per_line]
        lines.append("  " + ", ".join(f"0x{b:02x}" for b in chunk))
    return ",\n".join(lines)


def sync() -> None:
    if not SRC_HTML.exists():
        print(f"[sync_web_ui] {SRC_HTML} not found, skipping.")
        return
    raw_bytes = SRC_HTML.read_bytes()
    html = raw_bytes.decode("utf-8")
    gz_bytes = gzip.compress(raw_bytes, compresslevel=9, mtime=0)
    header = (
        "#pragma once\n"
        "// AUTO-GENERATED from web/index.html by scripts/sync_web_ui.py — do not edit directly.\n"
        "#include <stddef.h>\n"
        "#include <stdint.h>\n"
        "#include <pgmspace.h>\n\n"
        f"constexpr size_t WEB_UI_HTML_GZ_LEN = {len(gz_bytes)};\n"
        f"const uint8_t WEB_UI_HTML_GZ[{len(gz_bytes)}] PROGMEM = {{\n"
        f"{format_c_array(gz_bytes)}\n"
        "};\n"
    )
    if not (DST_HDR.exists() and DST_HDR.read_text(encoding="utf-8") == header):
        DST_HDR.write_text(header, encoding="utf-8")
        ratio = (100.0 * len(gz_bytes)) / max(1, len(raw_bytes))
        print(
            f"[sync_web_ui] Updated {DST_HDR.name} "
            f"({len(gz_bytes)} bytes gzipped from {len(raw_bytes)} bytes, {ratio:.1f}%)"
        )
    if DST_PAGES.parent.exists() and not (DST_PAGES.exists() and DST_PAGES.read_text(encoding="utf-8") == html):
        DST_PAGES.write_text(html, encoding="utf-8")
        print(f"[sync_web_ui] Updated docs/{DST_PAGES.name} ({len(raw_bytes)} bytes)")


# Works both when run directly and as a PlatformIO pre-script
sync()
