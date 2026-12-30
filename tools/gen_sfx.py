#!/usr/bin/env python3
"""OpenMCFPS v5.0 SFX generator:
- Unique, punchy, low-end-rich gunshot WAV for EVERY SINGLE CS2 firearm (w_01..w_34 + w_00 knife)!
- Warm, non-harsh reload, bolt, dry-fire empty click & UI click (low-passed soft mechanical sounds).
- Realistic boot landing thud, grenade shatter/fire/boom.
All compact 16 kHz 16-bit mono WAV so total SFX footprint stays < 400 KB!
"""
import math, os, random, struct, wave

RATE = 16000
OUT_DIR = os.path.join(os.path.dirname(__file__), "..", "assets", "sfx")


def write_wav(name, dur, fn, lp_alpha=0.22, drive=1.55, seed=1):
    rng = random.Random(seed)
    n = int(RATE * dur)
    buf = bytearray()
    lp = 0.0
    for i in range(n):
        t, u = i / RATE, i / max(1, n)
        raw = fn(t, u, rng)
        lp = lp * lp_alpha + raw * (1.0 - lp_alpha)
        v = max(-1.0, min(1.0, math.tanh(lp * drive)))
        buf += struct.pack("<h", int(v * 28500))
    os.makedirs(OUT_DIR, exist_ok=True)
    with wave.open(os.path.join(OUT_DIR, name), "wb") as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE); w.writeframes(buf)


def gun(t, u, r, f0, f1, crack, decay, punch=1.0, sil=False):
    env = (1.0 - u) ** decay
    sub = math.sin(6.283 * (f0 - (f0 - f1) * (u ** 0.42)) * t) * 0.85 * punch
    body = math.sin(6.283 * (f0 * 1.9 - (f0 * 1.4) * u) * t) * (0.28 if not sil else 0.14)
    snap = r.uniform(-1.0, 1.0) * (1.0 if u < 0.10 else 0.46) * crack
    tail = r.uniform(-1.0, 1.0) * (0.14 if sil else 0.28) * ((1.0 - u) ** 1.15)
    return (sub + body + snap + tail) * env


# (id, dur, f0, f1, crack, decay, punch, sil, lp_alpha)
SPECS = [
    (1,  0.14, 290, 88,  0.88, 2.2, 0.95, False, 0.20), # Glock-18
    (2,  0.11, 210, 82,  0.38, 2.8, 0.65, True,  0.50), # USP-S
    (3,  0.14, 265, 84,  0.90, 2.1, 1.00, False, 0.22), # P2000
    (4,  0.13, 310, 92,  0.92, 2.2, 0.96, False, 0.18), # Dualies
    (5,  0.16, 250, 74,  0.98, 2.0, 1.12, False, 0.20), # P250
    (6,  0.15, 340, 102, 0.95, 2.1, 1.02, False, 0.18), # Five-SeveN
    (7,  0.15, 275, 80,  0.96, 2.0, 1.08, False, 0.20), # Tec-9
    (8,  0.12, 300, 90,  0.90, 2.2, 1.00, False, 0.22), # CZ75-Auto
    (9,  0.32, 175, 48,  1.22, 1.4, 1.48, False, 0.16), # Deagle hand cannon
    (10, 0.34, 155, 44,  1.28, 1.35,1.55, False, 0.16), # R8 Revolver
    (11, 0.11, 360, 112, 0.82, 2.4, 0.90, False, 0.22), # MAC-10
    (12, 0.10, 410, 128, 0.78, 2.5, 0.86, False, 0.22), # MP9
    (13, 0.12, 345, 106, 0.86, 2.3, 0.94, False, 0.22), # MP7
    (14, 0.10, 240, 92,  0.42, 2.7, 0.70, True,  0.52), # MP5-SD
    (15, 0.16, 225, 68,  1.00, 1.9, 1.18, False, 0.22), # UMP-45
    (16, 0.11, 385, 118, 0.84, 2.3, 0.92, False, 0.20), # P90
    (17, 0.12, 320, 98,  0.80, 2.3, 0.88, False, 0.24), # PP-Bizon
    (18, 0.32, 128, 40,  1.26, 1.45,1.52, False, 0.18), # Nova
    (19, 0.29, 138, 44,  1.22, 1.55,1.46, False, 0.18), # XM1014
    (20, 0.34, 118, 36,  1.32, 1.40,1.58, False, 0.16), # MAG-7
    (21, 0.36, 110, 34,  1.35, 1.35,1.62, False, 0.16), # Sawed-Off
    (22, 0.21, 210, 60,  1.12, 1.65,1.35, False, 0.18), # M249
    (23, 0.18, 225, 66,  1.08, 1.75,1.28, False, 0.18), # Negev
    (24, 0.18, 260, 74,  1.02, 1.75,1.20, False, 0.20), # Galil AR
    (25, 0.16, 305, 92,  0.96, 1.90,1.08, False, 0.20), # FAMAS
    (26, 0.22, 225, 60,  1.16, 1.55,1.42, False, 0.17), # AK-47 deep thunder
    (27, 0.18, 285, 84,  1.02, 1.80,1.16, False, 0.19), # M4A4 crisp snap
    (28, 0.13, 250, 88,  0.46, 2.45,0.78, True,  0.48), # M4A1-S silenced
    (29, 0.19, 255, 72,  1.06, 1.72,1.22, False, 0.20), # SG 553
    (30, 0.18, 275, 80,  1.02, 1.78,1.16, False, 0.20), # AUG
    (31, 0.34, 185, 50,  1.18, 1.35,1.45, False, 0.17), # SSG 08 scout crack
    (32, 0.50, 125, 32,  1.42, 1.15,1.72, False, 0.14), # AWP monster cannon!
    (33, 0.26, 175, 48,  1.15, 1.48,1.38, False, 0.18), # G3SG1
    (34, 0.25, 190, 52,  1.12, 1.50,1.35, False, 0.18), # SCAR-20
]


def main():
    for old in os.listdir(OUT_DIR) if os.path.isdir(OUT_DIR) else []:
        if old.endswith(".wav"):
            os.remove(os.path.join(OUT_DIR, old))

    write_wav("w_00.wav", 0.13, lambda t, u, r: (r.uniform(-1, 1) * 0.65 * math.sin(3.14 * u) + math.sin(6.283 * (980 - 340 * u) * t) * 0.14), 0.35, 1.2, 1)
    for wid, dur, f0, f1, crk, dec, pch, sil, lpa in SPECS:
        write_wav(f"w_{wid:02d}.wav", dur, lambda t, u, r, a=f0, b=f1, c=crk, d=dec, p=pch, s=sil: gun(t, u, r, a, b, c, d, p, s), lpa, 1.55, 100 + wid)

    # Warm, pleasant, non-harsh utility/reload/empty sounds!
    write_wav("reload.wav", 0.24, lambda t, u, r: ((r.uniform(-0.28, 0.28) + math.sin(6.283 * 340 * t) * 0.28) if u < 0.24 else ((r.uniform(-0.30, 0.30) + math.sin(6.283 * 520 * t) * 0.32) if 0.62 < u < 0.90 else 0.0)), 0.55, 1.15, 50)
    write_wav("empty.wav",  0.06, lambda t, u, r: (math.sin(6.283 * 380 * t) * 0.28 + r.uniform(-0.12, 0.12)) * ((1 - u) ** 2.6), 0.68, 1.05, 51)
    write_wav("bolt.wav",   0.22, lambda t, u, r: ((r.uniform(-0.28, 0.28) + math.sin(6.283 * 620 * t) * 0.25) if u < 0.30 else ((r.uniform(-0.28, 0.28) + math.sin(6.283 * 460 * t) * 0.28) if 0.55 < u < 0.90 else 0.0)), 0.45, 1.15, 52)
    write_wav("hit.wav",    0.07, lambda t, u, r: (math.sin(6.283 * (780 - 240 * u) * t) * 0.40 + r.uniform(-0.18, 0.18)) * ((1 - u) ** 1.8), 0.42, 1.2, 53)
    write_wav("headshot.wav", 0.14, lambda t, u, r: (math.sin(6.283 * 1320 * t) * 0.36 + math.sin(6.283 * 1980 * t) * 0.24 + r.uniform(-0.20, 0.20)) * ((1 - u) ** 1.4), 0.35, 1.25, 54)
    write_wav("kill.wav",   0.18, lambda t, u, r: math.sin(6.283 * (523 if u < 0.45 else 784) * t) * (1 - u * 0.72) * 0.48, 0.45, 1.1, 55)
    write_wav("hurt.wav",   0.14, lambda t, u, r: (math.sin(6.283 * (145 - 80 * u) * t) * 0.65 + r.uniform(-0.30, 0.30)) * ((1 - u) ** 1.6), 0.38, 1.3, 56)
    write_wav("jump.wav",   0.14, lambda t, u, r: (math.sin(6.283 * (96 - 56 * u) * t) * 0.85 + r.uniform(-0.50, 0.50) * ((1 - u) ** 2.2)) * ((1 - u) ** 1.8), 0.32, 1.4, 57)
    write_wav("pickup.wav", 0.14, lambda t, u, r: math.sin(6.283 * (480 if u < 0.45 else 720) * t) * (1 - u * 0.7) * 0.42, 0.50, 1.1, 58)
    write_wav("beep.wav",   0.08, lambda t, u, r: math.sin(6.283 * 1760 * t) * (1 - u * 0.35) * 0.38, 0.40, 1.05, 59)
    write_wav("plant.wav",  0.24, lambda t, u, r: math.sin(6.283 * (660 if u < 0.5 else 990) * t) * 0.44, 0.45, 1.1, 60)
    write_wav("defuse.wav", 0.28, lambda t, u, r: math.sin(6.283 * (523 if u < 0.33 else (659 if u < 0.66 else 988)) * t) * 0.46, 0.45, 1.1, 61)
    write_wav("explode.wav", 0.62, lambda t, u, r: (r.uniform(-1, 1) * 1.10 + math.sin(6.283 * (78 - 44 * u) * t) * 0.96) * ((1 - u) ** 1.05), 0.24, 1.6, 62)
    write_wav("molotov.wav", 0.38, lambda t, u, r: (r.uniform(-0.85, 0.85) * ((1 - u) ** 0.7) + (math.sin(6.283 * 1850 * t) * 0.25 if u < 0.12 else 0.0)), 0.30, 1.35, 63)
    write_wav("click.wav",  0.035, lambda t, u, r: math.sin(6.283 * 640 * t) * 0.28 * ((1 - u) ** 2.8), 0.65, 1.05, 64)

    files = sorted(os.listdir(OUT_DIR))
    print(f"Generated {len(files)} unique v5 wav files ({sum(os.path.getsize(os.path.join(OUT_DIR, f)) for f in files)/1024:.1f} KB total)")


if __name__ == "__main__":
    main()
