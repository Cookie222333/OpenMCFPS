#!/usr/bin/env python3
"""Generate crisp 1m Minecraft-style voxel maps (.omcv) strictly aligned with assets/maps/*.txt.

Preserves 100% of collision/BFS/spawn/bomb-site alignment while carving authentic MC 1m architecture:
  - Dust2: chiseled sandstone plinths, cut sandstone courses, stone-brick corner pilasters, battlements,
           dark-oak crossbeams & double doors, striped bazaar wool canopies, glowing lanterns & palm trees.
  - Aim_Botz: quartz & light-gray concrete arena walls, iron skylight trusses, glowstone light strips,
              tactical lane markings & crisp wooden/steel cover crates.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from import_schem import write_omcv


def load_txt_grid(path: str):
    rows = []
    with open(path, "r", encoding="utf-8") as fp:
        for line in fp:
            s = line.rstrip("\r\n")
            if not s or s.startswith("@"):
                continue
            rows.append(s)
    return rows


def set_v(buf, sx, sy, sz, x, y, z, bid):
    if 0 <= x < sx and 0 <= y < sy and 0 <= z < sz:
        buf[(y * sz + z) * sx + x] = bid


def get_v(buf, sx, sy, sz, x, y, z):
    if 0 <= x < sx and 0 <= y < sy and 0 <= z < sz:
        return buf[(y * sz + z) * sx + x]
    return 0


def is_wall_char(ch: str) -> bool:
    return ch in ("#", "r", "P")


def build_dust2(txt_path: str, out_path: str):
    rows = load_txt_grid(txt_path)
    gh, gw = len(rows), len(rows[0])
    sx, sy, sz = gw * 2, 11, gh * 2
    buf = bytearray(sx * sy * sz)

    def char_at(gx, gz):
        if 0 <= gx < gw and 0 <= gz < gh:
            return rows[gz][gx]
        return "#"

    for gz in range(gh):
        for gx in range(gw):
            ch = char_at(gx, gz)
            x0, z0 = gx * 2, gz * 2

            # Layer y=0: Detailed 1m MC ground floor (world y = -1..0m)
            for dz in range(2):
                for dx in range(2):
                    wx, wz = x0 + dx, z0 + dz
                    if ch in ("g", "T", "t", "O"):
                        bid = 10 if (wx + wz) % 4 == 0 else (22 if (wx + wz) & 1 else 9)
                    elif ch == "a":
                        bid = 17 if (dx == 0 and dz == 0) else 5
                    elif ch == "b":
                        bid = 18 if (dx == 0 and dz == 0) else 5
                    else:
                        pat = (wx * 3 + wz * 5) % 11
                        bid = 2 if pat < 4 else (1 if pat < 8 else (3 if pat < 10 else 27))
                    set_v(buf, sx, sy, sz, wx, 0, wz, bid)

            # Walls: 1m multi-course sandstone, corner pilasters, terracotta trim & battlements!
            if ch in ("#", "r", "P"):
                h = 6 if ch != "r" else 7
                n_open = not is_wall_char(char_at(gx, gz - 1))
                s_open = not is_wall_char(char_at(gx, gz + 1))
                w_open = not is_wall_char(char_at(gx - 1, gz))
                e_open = not is_wall_char(char_at(gx + 1, gz))
                any_open = n_open or s_open or w_open or e_open
                for dz in range(2):
                    for dx in range(2):
                        wx, wz = x0 + dx, z0 + dz
                        corner = ((wx % 4 == 0) and (wz % 4 == 0))
                        for y in range(1, h + 1):
                            if ch == "P":
                                bid = 12 if y in (1, h) else 10
                            elif y == 1:
                                bid = 4  # chiseled sandstone plinth
                            elif y == h - 1:
                                bid = 7 if (wx + wz) % 3 == 0 else 3  # terracotta/cut band
                            elif y == h:
                                bid = 16 if ((gx + gz) % 5 == 0 and any_open) else 2
                            elif corner and any_open:
                                bid = 10  # stone brick pilaster
                            else:
                                bid = 3 if (y % 2 == 0) else 1
                            set_v(buf, sx, sy, sz, wx, y, wz, bid)
                        # Authentic crenellated desert parapet crenellation on exposed wall tops
                        if any_open and ((wx + wz) & 1) == 0:
                            set_v(buf, sx, sy, sz, wx, h + 1, wz, 3 if ch != "r" else 7)
                        # Subtle hanging wooden beam under exposed wall ledges
                        if any_open and (wx % 6 == 0 or wz % 6 == 0):
                            set_v(buf, sx, sy, sz, wx, h, wz, 15)

            elif ch == "p":  # waist-high parapet
                for dz in range(2):
                    for dx in range(2):
                        set_v(buf, sx, sy, sz, x0 + dx, 1, z0 + dz, 4 if (dx + dz) & 1 else 3)

            elif ch in ("=", "x"):  # detailed wooden crate with dark-oak strap
                for dz in range(2):
                    for dx in range(2):
                        set_v(buf, sx, sy, sz, x0 + dx, 1, z0 + dz, 13 if (dx ^ dz) else 14)

            elif ch == "+":  # double stacked crate
                for y in (1, 2):
                    for dz in range(2):
                        for dx in range(2):
                            bid = 16 if (y == 2 and dx == 0 and dz == 0) else (13 if (y + dx + dz) & 1 else 14)
                            set_v(buf, sx, sy, sz, x0 + dx, y, z0 + dz, bid)

            elif ch == "^":
                for dz in range(2):
                    for dx in range(2):
                        set_v(buf, sx, sy, sz, x0 + dx, 1, z0 + dz, 2)

            elif ch == "D":  # authentic Dust2 dark-oak double doors with iron bands
                for y in range(1, 5):
                    for dz in range(2):
                        for dx in range(2):
                            bid = 24 if (y == 2 and dx == 1) else (16 if y in (1, 4) else 14)
                            set_v(buf, sx, sy, sz, x0 + dx, y, z0 + dz, bid)

            elif ch in ("1", "2", "3", "4", "5", "6"):
                lv = max(1, min(4, (int(ch) + 1) // 2))
                for y in range(1, lv + 1):
                    for dz in range(2):
                        for dx in range(2):
                            set_v(buf, sx, sy, sz, x0 + dx, y, z0 + dz, 3 if y == lv else 1)

            elif ch in ("T", "t"):  # vaulted tunnel ceiling with glowing lantern blocks
                for y in range(4, 7):
                    for dz in range(2):
                        for dx in range(2):
                            if y == 4 and dx == 0 and dz == 0 and (gx + gz) % 4 == 0:
                                bid = 29  # warm tunnel lantern!
                            elif y == 4:
                                bid = 15 if (gx % 3 == 0) else 21
                            else:
                                bid = 10 if (ch == "t") else 1
                            set_v(buf, sx, sy, sz, x0 + dx, y, z0 + dz, bid)

            elif ch == "O":  # walkable overpass bridge
                for dz in range(2):
                    for dx in range(2):
                        set_v(buf, sx, sy, sz, x0 + dx, 3, z0 + dz, 3 if (dx + dz) & 1 else 2)
                        set_v(buf, sx, sy, sz, x0 + dx, 4, z0 + dz, 15 if (gx % 2 == 0 and dz == 0) else 0)

            elif ch == "W":  # window wall (low parapet + arch lintel)
                for dz in range(2):
                    for dx in range(2):
                        set_v(buf, sx, sy, sz, x0 + dx, 1, z0 + dz, 4)
                        set_v(buf, sx, sy, sz, x0 + dx, 4, z0 + dz, 15)
                        set_v(buf, sx, sy, sz, x0 + dx, 5, z0 + dz, 3)

            elif ch == "C":  # bazaar striped wool canopy overhead (walkable underneath!)
                c1 = 17 if (gx + gz) & 1 else 18
                for dz in range(-1, 3):
                    for dx in range(-1, 3):
                        set_v(buf, sx, sy, sz, x0 + dx, 5, z0 + dz, c1 if (dx + dz) % 2 == 0 else 20)
                set_v(buf, sx, sy, sz, x0 - 1, 4, z0 - 1, 31)
                set_v(buf, sx, sy, sz, x0 + 2, 4, z0 + 2, 31)

            elif ch == "L":  # glowing street lantern post
                set_v(buf, sx, sy, sz, x0, 1, z0, 31)
                set_v(buf, sx, sy, sz, x0, 2, z0, 31)
                set_v(buf, sx, sy, sz, x0, 3, z0, 29)

            elif ch == "F":  # desert MC palm tree
                for y in range(1, 6):
                    set_v(buf, sx, sy, sz, x0, y, z0, 15)
                set_v(buf, sx, sy, sz, x0, 6, z0, 25)
                for ox, oz in ((1, 0), (-1, 0), (0, 1), (0, -1), (2, 0), (-2, 0), (0, 2), (0, -2)):
                    set_v(buf, sx, sy, sz, x0 + ox, 6, z0 + oz, 25)
                for ox, oz in ((2, 0), (-2, 0), (0, 2), (0, -2)):
                    set_v(buf, sx, sy, sz, x0 + ox, 5, z0 + oz, 25)

    sz_b = write_omcv(out_path, sx, sy, sz, buf, 0.0, -1.0, 0.0, 1.0)
    print(f"[gen_voxel_maps] Dust2 -> {out_path} ({sx}x{sy}x{sz}, {sz_b/1024:.1f} KB)")


def build_aim_botz(txt_path: str, out_path: str):
    rows = load_txt_grid(txt_path)
    gh, gw = len(rows), len(rows[0])
    sx, sy, sz = gw * 2, 10, gh * 2
    buf = bytearray(sx * sy * sz)

    for gz in range(gh):
        for gx in range(gw):
            ch = rows[gz][gx]
            x0, z0 = gx * 2, gz * 2
            for dz in range(2):
                for dx in range(2):
                    wx, wz = x0 + dx, z0 + dz
                    border = (gx in (4, gw - 5) or gz in (4, gh - 5))
                    if border:
                        bid = 18 if (wx + wz) % 2 == 0 else 21
                    elif ch == "g":
                        bid = 23 if ((wx // 2 + wz // 2) & 1) else 22
                    else:
                        bid = 21 if (wx + wz) % 4 == 0 else 22
                    set_v(buf, sx, sy, sz, wx, 0, wz, bid)

            if ch in ("#", "r", "P"):
                for y in range(1, 7):
                    for dz in range(2):
                        for dx in range(2):
                            if ch == "r":
                                bid = 29 if (y == 5) else (24 if y == 6 else 21)
                            elif ch == "P":
                                bid = 24 if y in (1, 6) else 23
                            else:
                                bid = 21 if y in (1, 6) else (23 if y in (2, 5) else 22)
                            set_v(buf, sx, sy, sz, x0 + dx, y, z0 + dz, bid)
            elif ch == "=":
                for dz in range(2):
                    for dx in range(2):
                        set_v(buf, sx, sy, sz, x0 + dx, 1, z0 + dz, 13 if (dx ^ dz) else 14)
            elif ch == "1":
                # Keep Aim_Botz center ring flush as inlaid quartz/slate floor tiles (no pit wall!)
                for dz in range(2):
                    for dx in range(2):
                        set_v(buf, sx, sy, sz, x0 + dx, 0, z0 + dz, 23 if (dx + dz) & 1 else 21)
            elif ch == "L":
                for y in range(1, 4):
                    set_v(buf, sx, sy, sz, x0, y, z0, 31 if y < 3 else 29)

    # Overhead sleek iron skylight crossbeams + glowstone strips
    for x in range(8, sx - 8, 12):
        for z in range(4, sz - 4):
            set_v(buf, sx, sy, sz, x, 8, z, 31)
            if z % 6 == 0:
                set_v(buf, sx, sy, sz, x, 7, z, 29)
    for z in range(8, sz - 8, 16):
        for x in range(4, sx - 4):
            set_v(buf, sx, sy, sz, x, 8, z, 31)

    sz_b = write_omcv(out_path, sx, sy, sz, buf, 0.0, -1.0, 0.0, 1.0)
    print(f"[gen_voxel_maps] Aim_Botz -> {out_path} ({sx}x{sy}x{sz}, {sz_b/1024:.1f} KB)")


def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    build_dust2(os.path.join(root, "assets", "maps", "dust2.txt"), os.path.join(root, "assets", "maps", "dust2.omcv"))
    build_aim_botz(os.path.join(root, "assets", "maps", "aim_botz.txt"), os.path.join(root, "assets", "maps", "aim_botz.omcv"))


if __name__ == "__main__":
    main()
