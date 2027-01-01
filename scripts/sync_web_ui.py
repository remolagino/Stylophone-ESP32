#!/usr/bin/env python3
"""Sync web/index.html -> include/web_ui.h (gzip PROGMEM) + docs/studio.html before PlatformIO builds."""
import gzip
import re
import sys
from pathlib import Path

if "__file__" in globals():
    ROOT = Path(__file__).resolve().parent.parent
else:
    Import("env")  # type: ignore[name-defined]
    ROOT = Path(env.subst("$PROJECT_DIR"))  # type: ignore[name-defined]

SRC_HTML = ROOT / "web" / "index.html"
SRC_CSS = ROOT / "web" / "style.css"
SRC_JS = ROOT / "web" / "app.js"
DST_HDR = ROOT / "include" / "web_ui.h"
DST_PAGES = ROOT / "docs" / "studio.html"

CSS_LINK_TAG = '<link rel="stylesheet" href="style.css">'
JS_SRC_TAG = '<script src="app.js"></script>'


def assemble_html() -> str:
    """Assemble web/index.html + web/style.css + web/app.js en un unique HTML autonome."""
    html = SRC_HTML.read_text(encoding="utf-8")
    if CSS_LINK_TAG in html:
        if not SRC_CSS.exists():
            print(f"[sync_web_ui] ERREUR : {SRC_CSS} introuvable.", file=sys.stderr)
            sys.exit(1)
        css = SRC_CSS.read_text(encoding="utf-8")
        html = html.replace(CSS_LINK_TAG, "<style>" + css + "</style>", 1)
    if JS_SRC_TAG in html:
        if not SRC_JS.exists():
            print(f"[sync_web_ui] ERREUR : {SRC_JS} introuvable.", file=sys.stderr)
            sys.exit(1)
        js = SRC_JS.read_text(encoding="utf-8")
        html = html.replace(JS_SRC_TAG, "<script>" + js + "</script>", 1)
    return html


def _strip_js_and_check_brackets(js: str, errors: list) -> str:
    """Équilibre (), {}, [] en ignorant commentaires, chaînes et littéraux regex, et renvoie le code nu."""
    stack = []
    code_chars = []
    i, n = 0, len(js)
    in_str, in_lc, in_bc = None, False, False
    in_re, re_class = False, False
    last_sig = ""
    line = 1
    # Tokens précédant un '/' qui indiquent un littéral regex (pas une division)
    re_prev = set("=([{,;:!?&|+-*~^%<>")
    while i < n:
        c = js[i]
        if c == "\n":
            line += 1
            in_lc = False
            in_re = False
            re_class = False
            code_chars.append("\n")
            i += 1
            continue
        if in_lc:
            i += 1
            continue
        if in_bc:
            if c == "*" and i + 1 < n and js[i + 1] == "/":
                in_bc = False
                i += 2
            else:
                i += 1
            continue
        if in_str:
            if c == "\\":
                i += 2
                continue
            if c == in_str:
                in_str = None
                last_sig = "'"
            i += 1
            continue
        if in_re:
            if c == "\\":
                i += 2
                continue
            if c == "[":
                re_class = True
            elif c == "]":
                re_class = False
            elif c == "/" and not re_class:
                in_re = False
                last_sig = "'"
            i += 1
            continue
        if c == "/" and i + 1 < n:
            if js[i + 1] == "/":
                in_lc = True
                i += 2
                continue
            if js[i + 1] == "*":
                in_bc = True
                i += 2
                continue
            if last_sig == "" or last_sig in re_prev:
                in_re = True
                re_class = False
                i += 1
                continue
        if c in "\"'`":
            in_str = c
            i += 1
            continue
        code_chars.append(c)
        if not c.isspace():
            last_sig = c
        if c in "({[":
            stack.append((c, line))
        elif c in ")}]":
            want = {")": "(", "}": "{", "]": "["}[c]
            if not stack or stack[-1][0] != want:
                errors.append(f"JS déséquilibré : '{c}' inattendu (ligne script {line})")
                break
            stack.pop()
        i += 1
    else:
        if stack:
            errors.append(f"JS non fermé en fin de <script> : {stack[-3:]}")
    return "".join(code_chars)


def validate_html(html: str) -> None:
    """Garde-fou rapide (<0.1s) bloquant tout build PlatformIO si web/index.html est cassé."""
    errors = []
    if "</html>" not in html:
        errors.append("balise </html> manquante (fichier tronqué ?)")
    if "[truncated" in html:
        errors.append("marqueur '[truncated' détecté dans web/index.html")
    # Lint CSS compatibilité tablette 2019 (pas de inset: ni writing-mode: vertical-*)
    if "<style>" in html and "</style>" in html:
        css = html.split("<style>", 1)[1].split("</style>", 1)[0]
        css_nc = re.sub(r"/\*.*?\*/", "", css, flags=re.S)
        if re.search(r"(?:^|[;{]\s*)inset\s*:", css_nc):
            errors.append("CSS 'inset:' détecté (incompatible Safari/Chromium 2019 -> utiliser top/right/bottom/left)")
        if re.search(r"writing-mode\s*:\s*vertical", css_nc):
            errors.append("CSS 'writing-mode: vertical-*' détecté (incompatible faders tablette 2019)")
    if html.count("<script>") != 1 or html.count("</script>") != 1:
        errors.append(f"balises <script> déséquilibrées ({html.count('<script>')}/{html.count('</script>')})")
    else:
        js = html.split("<script>")[1].split("</script>")[0]
        ids = set(re.findall(r'id="([^"]+)"', html))
        refs = set(re.findall(r"""getElementById\(\s*['"]([a-zA-Z0-9_-]+)['"]\s*\)""", js))
        missing = sorted(refs - ids)
        if missing:
            errors.append(f"IDs DOM manquants : {missing[:8]}")
        stripped_js = _strip_js_and_check_brackets(js, errors)
        es2020 = re.findall(r"\?\.|\?\?", stripped_js)
        if es2020:
            errors.append(f"{len(es2020)} opérateur(s) ES2020 (?./??) interdit(s) (compatibilité tablette 2019)")
    if errors:
        print("[sync_web_ui] ERREUR DE VALIDATION web/index.html — build bloqué :", file=sys.stderr)
        for err in errors:
            print(f"  - {err}", file=sys.stderr)
        sys.exit(1)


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
    html = assemble_html()
    validate_html(html)
    raw_bytes = html.encode("utf-8")
    gz_bytes = gzip.compress(raw_bytes, compresslevel=9, mtime=0)
    header = (
        "#pragma once\n"
        "// AUTO-GENERATED from web/{index.html,style.css,app.js} by scripts/sync_web_ui.py — do not edit directly.\n"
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


# Works both when run directly and as a PlatformIO pre-script (but not when imported as a module)
if "__file__" not in globals() or __name__ == "__main__":
    sync()
