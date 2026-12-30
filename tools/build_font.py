#!/usr/bin/env python3
"""Instantiate static Noto Sans SC (wght=550, SIL OFL 1.1) and subset -> assets/fonts/openmcfps_zh.ttf."""
import glob
import os
import shutil
import struct
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont
from fontTools.subset import Options, Subsetter, save_font

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
SRC_TTF = os.path.join(ROOT, "build", "tmp", "notosc", "NotoSansSC-Medium.ttf")
SRC_OFL = os.path.join(ROOT, "build", "tmp", "notosc", "OFL.txt")
OUT_DIR = os.path.join(ROOT, "assets", "fonts")
OUT_TTF = os.path.join(OUT_DIR, "openmcfps_zh.ttf")
OUT_CPS = os.path.join(OUT_DIR, "codepoints.bin")


def collect_codepoints():
    cps = set(range(32, 127))
    for ch in "「」『』【】·—…，。！？：；（）《》、～×±°•●★☆→←↑↓▲▼◆◇":
        cps.add(ord(ch))
    for pat in ("client/*.c", "client/*.h", "shared/*.c", "shared/*.h", "server/*.c", "server/*.h"):
        for path in glob.glob(os.path.join(ROOT, pat)):
            with open(path, "r", encoding="utf-8", errors="ignore") as f:
                for ch in f.read():
                    o = ord(ch)
                    if o >= 128:
                        cps.add(o)
    # Add GB2312 Level-1 common Simplified Chinese characters (3,755 chars)
    for r in range(0xB0, 0xD8):
        for c in range(0xA1, 0xFF):
            if r == 0xD7 and c >= 0xFA:
                continue
            try:
                ch = bytes([r, c]).decode("gb18030")
                cps.add(ord(ch))
            except UnicodeDecodeError:
                pass
    extra = (
        "雷霆锐锋羽影牙重锤蜂鸣流光裂石天穹星轨断界折刀急停爆破准心披风皮肤"
        "无框倍镜狙击全息红点开镜腰射换弹切枪购买冷却倒计时炸弹包点安放拆除"
        "荒漠迷城沙漠二号暗道中门小道警家匪家窗口全屏无边框分辨率灵敏度雷达"
    )
    for ch in extra:
        cps.add(ord(ch))
    return sorted(cps)


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    cps = collect_codepoints()
    font = TTFont(SRC_TTF)
    if "fvar" in font:
        font = instantiateVariableFont(font, {"wght": 550}, inplace=True)
    avail = set(font.getBestCmap().keys())
    cps = [cp for cp in cps if cp in avail]

    opts = Options()
    opts.hinting = False
    opts.desubroutinize = True
    opts.layout_features = ["kern"]
    subsetter = Subsetter(options=opts)
    subsetter.populate(unicodes=cps)
    subsetter.subset(font)
    save_font(font, OUT_TTF, opts)

    with open(OUT_CPS, "wb") as f:
        f.write(struct.pack("<I", len(cps)))
        for cp in cps:
            f.write(struct.pack("<i", cp))

    if os.path.exists(SRC_OFL):
        shutil.copy2(SRC_OFL, os.path.join(OUT_DIR, "OFL.txt"))

    ttf_kb = os.path.getsize(OUT_TTF) / 1024.0
    cps_kb = os.path.getsize(OUT_CPS) / 1024.0
    print(f"Font subset OK: {len(cps)} glyphs -> openmcfps_zh.ttf ({ttf_kb:.1f} KB), codepoints.bin ({cps_kb:.1f} KB)")


if __name__ == "__main__":
    main()
