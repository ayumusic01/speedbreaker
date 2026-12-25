#!/usr/bin/env python3
# SpeedBreaker runtime. GPL-3.0-or-later (see COPYING).
#
# Makes the Chinese interface's font (runtime/thirdparty/noto/NotoSansSC-Medium.ttf)
# from Noto Sans SC's variable font. Run it again only if the subset's character
# set must change (the UI's Chinese text is already covered):
#
#   python3 -m pip install fonttools
#   curl -L -o /tmp/NotoSansSC-VF.ttf \
#       https://github.com/google/fonts/raw/main/ofl/notosanssc/NotoSansSC%5Bwght%5D.ttf
#   python3 scripts/zh_cn_font.py /tmp/NotoSansSC-VF.ttf
#
# The subset keeps Noto Sans SC at Medium (wght 500, to match Roboto Medium):
# ASCII, Latin-1, common punctuation and symbols, and every character of
# GB2312 (6763 Chinese characters, which covers the interface and then some,
# so edits to the Chinese text don't need a new font). Noto Sans SC is under
# the SIL Open Font License 1.1 (runtime/thirdparty/noto/OFL.txt).
import sys
from pathlib import Path

from fontTools import subset
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont


def GB2312() -> set[int]:
    chars: set[int] = set()
    for hi in range(0xA1, 0xF8):
        for lo in range(0xA1, 0xFF):
            try:
                chars.add(ord(bytes([hi, lo]).decode("gb2312")))
            except UnicodeDecodeError:
                pass
    return chars


def main() -> int:
    if len(sys.argv) != 2:
        print(__doc__ or "usage: zh_cn_font.py <NotoSansSC[wght].ttf>")
        return 2
    out = Path(__file__).resolve().parent.parent / "runtime" / "thirdparty" / "noto" / "NotoSansSC-Medium.ttf"
    out.parent.mkdir(parents=True, exist_ok=True)

    font = TTFont(sys.argv[1])
    instantiateVariableFont(font, {"wght": 500}, inplace=True)

    codes = set(range(0x20, 0x7F)) | set(range(0xA0, 0x100)) | GB2312()
    for lo, hi in (
        (0x2000, 0x206F),  # general punctuation: quotes, dashes, ellipsis
        (0x2100, 0x214F),  # letterlike symbols: (TM), (R)
        (0x2190, 0x21FF),  # arrows
        (0x2200, 0x22FF),  # maths
        (0x25A0, 0x25FF),  # geometric shapes: the arrows' look-alikes
        (0x3000, 0x303F),  # CJK punctuation
        (0xFF00, 0xFFEF),  # fullwidth forms
    ):
        codes |= set(range(lo, hi + 1))
    codes.discard(0x7F)

    options = subset.Options()
    options.layout_features = ["*"]
    options.name_IDs = ["*"]
    options.name_legacy = True
    options.notdef_outline = True
    options.recalc_bounds = True
    options.recalc_timestamp = False
    options.glyph_names = False
    subsetter = subset.Subsetter(options=options)
    subsetter.populate(unicodes=codes)
    subsetter.subset(font)

    font.save(out)
    print(f"{out}: {out.stat().st_size} bytes, {len(font.getBestCmap())} characters")
    return 0


if __name__ == "__main__":
    sys.exit(main())
