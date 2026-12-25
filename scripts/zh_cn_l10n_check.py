#!/usr/bin/env python3
# SpeedBreaker runtime. GPL-3.0-or-later (see COPYING).
#
# Checks the Chinese interface's translation table (runtime/ui/l10n_zh_cn.cpp):
#   - keys are unique, and every key and translation is non-empty;
#   - the printf / std::format placeholders of each translation match its
#     English original (same specifiers, same order, same count), so a
#     caller's arguments still line up;
#   - every character of every translation is in the embedded font, Noto Sans
#     SC Medium subset to ASCII, Latin-1, punctuation, symbols, arrows and
#     GB2312 by scripts/zh_cn_font.py (runtime/thirdparty/noto).
# Run: python3 scripts/zh_cn_l10n_check.py   (no third-party modules needed)
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TABLE = ROOT / "runtime" / "ui" / "l10n_zh_cn.cpp"

STRING = r'"(?:[^"\\]|\\.)*"'
ENTRY = re.compile(r"\{\s*(" + STRING + r'(?:\s*' + STRING + r')*)\s*,\s*(' + STRING + r'(?:\s*' + STRING + r')*)\s*\}')
# A digit just before '%' is a percentage in prose ("5% faster"), not a conversion.
PRINTF = re.compile(r"(?<![0-9])%(?:%|[-+ #0]*[0-9*]*(?:\.[0-9*]+)?(?:hh|h|ll|l|j|z|t|L)?[diuoxXfFeEgGaAcspn])")
FORMAT = re.compile(r"\{[^{}]*\}")

# The character ranges scripts/zh_cn_font.py keeps (besides GB2312 and Latin-1).
EXTRA_RANGES = (
    (0x20, 0x7F),    # ASCII
    (0xA0, 0x100),   # Latin-1
    (0x2000, 0x206F),  # general punctuation
    (0x2100, 0x214F),  # letterlike symbols
    (0x2190, 0x21FF),  # arrows
    (0x2200, 0x22FF),  # maths
    (0x25A0, 0x25FF),  # geometric shapes
    (0x3000, 0x303F),  # CJK punctuation
    (0xFF00, 0xFFEF),  # fullwidth forms
)


def unescape(text: str) -> str:
    # The table uses C escapes: \" \\ \n and the like. Decode the common ones.
    out = []
    i = 0
    simple = {"n": "\n", "t": "\t", "\\": "\\", '"': '"', "'": "'", "0": "\0"}
    while i < len(text):
        c = text[i]
        if c == "\\" and i + 1 < len(text):
            nxt = text[i + 1]
            out.append(simple.get(nxt, nxt))
            i += 2
        else:
            out.append(c)
            i += 1
    return "".join(out)


def literals(group: str) -> str:
    parts = re.findall(r'"((?:[^"\\]|\\.)*)"', group)
    return unescape("".join(parts))


def in_font(ch: str) -> bool:
    cp = ord(ch)
    if any(lo <= cp < hi for lo, hi in EXTRA_RANGES):
        return True
    try:
        ch.encode("gb2312")
        return True
    except UnicodeEncodeError:
        return False


def printf_placeholders(text: str) -> list[str]:
    return [m for m in PRINTF.findall(text) if m != "%%"]


def format_placeholders(text: str) -> list[str]:
    return FORMAT.findall(text.replace("{{", "\0").replace("}}", "\0"))


def main() -> int:
    source = TABLE.read_text(encoding="utf-8")
    entries = []
    for m in ENTRY.finditer(source):
        en = literals(m.group(1))
        zh = literals(m.group(2))
        entries.append((en, zh))
    errors = []
    seen = {}
    for en, zh in entries:
        if not en or not zh:
            errors.append(f"empty key or translation: {en!r} -> {zh!r}")
            continue
        if en in seen:
            errors.append(f"duplicate key: {en!r}")
        seen[en] = zh
        a_en, a_zh = printf_placeholders(en), printf_placeholders(zh)
        if a_en != a_zh:
            errors.append(f"printf placeholders differ: {en!r} ({a_en}) -> {zh!r} ({a_zh})")
        # std::format fields may be numbered; compare their count and order of
        # argument indices where both sides are simple "{}" fields.
        f_en, f_zh = format_placeholders(en), format_placeholders(zh)
        if f_en != f_zh:
            # Allow a reordered but equal multiset of plain "{}" fields only.
            if not (all(f == "{}" for f in f_en) and all(f == "{}" for f in f_zh) and len(f_en) == len(f_zh)):
                errors.append(f"std::format fields differ: {en!r} ({f_en}) -> {zh!r} ({f_zh})")
        bad = sorted({ch for ch in zh if not in_font(ch)})
        if bad:
            chars = " ".join(f"U+{ord(c):04X} {c!r}" for c in bad)
            errors.append(f"characters not in the embedded font: {chars}  in {zh!r}")
    print(f"l10n: {len(entries)} entries, {len(seen)} unique keys")
    if errors:
        for e in errors:
            print("ERROR:", e)
        print(f"{len(errors)} problem(s)")
        return 1
    print("ok: unique keys, matching placeholders, all characters in the font")
    return 0


if __name__ == "__main__":
    sys.exit(main())
