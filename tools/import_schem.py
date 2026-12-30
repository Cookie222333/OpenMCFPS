#!/usr/bin/env python3
"""Import a Minecraft Java Sponge Schematic (.schem v2/v3) into OpenMCFPS (.omcv v2 + .txt).

Encodes true 3D voxel geometry into .omcv:
  - low 5 bits  (0..31): MC block material atlas ID
  - high 3 bits (0..3) : shape (0=full, 1=bottom slab/stair/bed, 2=top slab, 3=fence/bars/wall)
And builds a matching 60x60 radar/metadata .txt with verified 3D world spawn & bomb-site coords!
"""
import argparse
import gzip
import os
import struct
from collections import deque


class NbtReader:
    def __init__(self, data: bytes):
        self.d = data
        self.p = 0

    def u8(self): v = self.d[self.p]; self.p += 1; return v
    def i16(self): v = struct.unpack_from(">h", self.d, self.p)[0]; self.p += 2; return v
    def i32(self): v = struct.unpack_from(">i", self.d, self.p)[0]; self.p += 4; return v
    def i64(self): v = struct.unpack_from(">q", self.d, self.p)[0]; self.p += 8; return v
    def f32(self): v = struct.unpack_from(">f", self.d, self.p)[0]; self.p += 4; return v
    def f64(self): v = struct.unpack_from(">d", self.d, self.p)[0]; self.p += 8; return v

    def string(self):
        n = struct.unpack_from(">H", self.d, self.p)[0]; self.p += 2
        s = self.d[self.p:self.p + n].decode("utf-8", errors="replace")
        self.p += n
        return s

    def payload(self, tag):
        if tag == 1: return self.u8()
        if tag == 2: return self.i16()
        if tag == 3: return self.i32()
        if tag == 4: return self.i64()
        if tag == 5: return self.f32()
        if tag == 6: return self.f64()
        if tag == 7: n = self.i32(); b = self.d[self.p:self.p + n]; self.p += n; return b
        if tag == 8: return self.string()
        if tag == 9: sub = self.u8(); n = self.i32(); return [self.payload(sub) for _ in range(max(0, n))]
        if tag == 10:
            out = {}
            while True:
                t = self.u8()
                if t == 0: break
                name = self.string(); out[name] = self.payload(t)
            return out
        if tag == 11: n = self.i32(); self.p += 4 * max(0, n); return []
        if tag == 12: n = self.i32(); self.p += 8 * max(0, n); return []
        raise ValueError(f"Unknown NBT tag {tag}")

    def read_root(self):
        if self.u8() != 10:
            raise ValueError("Root NBT tag must be TAG_Compound")
        _ = self.string()
        return self.payload(10)


def decode_varints(buf: bytes, count: int):
    out = []
    i, n = 0, len(buf)
    while i < n and len(out) < count:
        val, shift = 0, 0
        while True:
            b = buf[i]; i += 1
            val |= (b & 0x7F) << shift
            if not (b & 0x80): break
            shift += 7
        out.append(val)
    return out


def mc_block_to_omcv(name: str) -> int:
    low = name.lower()
    base = low.split("[", 1)[0].replace("minecraft:", "")
    props = low.split("[", 1)[1] if "[" in low else ""

    # Passable non-solid decals & clutter (IMPORTANT: exact-match air so 'stairs' is NEVER matched!)
    if base in ("air", "cave_air", "void_air", "water", "flowing_water", "lava", "flowing_lava",
                "short_grass", "tall_grass", "grass", "fern", "large_fern", "dead_bush", "barrier", "vine") or \
       any(k in base for k in ("torch", "flower", "poppy", "dandelion", "sign", "banner", "head", "skull",
                               "ladder", "button", "lever", "tripwire", "string", "carpet", "rail",
                               "pressure_plate", "sapling")):
        return 0
    if "trapdoor" in base and "open=true" in props:
        return 0  # decorative wall shutters shouldn't obstruct corridors

    # Material (low 5 bits: 1..31)
    if "mushroom_stem" in base or "white_concrete" in base or "bone_block" in base: mat = 23
    elif "chiseled_sandstone" in base: mat = 4
    elif "cut_sandstone" in base: mat = 3
    elif "smooth_sandstone" in base: mat = 2
    elif "red_sandstone" in base: mat = 5
    elif "sandstone" in base: mat = 1
    elif "orange_terracotta" in base: mat = 7
    elif "gray_terracotta" in base: mat = 8
    elif "terracotta" in base or ("bricks" in base and "stone" not in base) or "granite" in base: mat = 6
    elif "diorite" in base: mat = 23
    elif "mossy_stone_brick" in base: mat = 11
    elif "chiseled_stone_brick" in base: mat = 12
    elif "stone_brick" in base or "andesite" in base: mat = 10
    elif "cobblestone" in base or "stone" in base: mat = 9
    elif "dark_oak" in base or "nether_brick" in base: mat = 16
    elif "stripped_acacia" in base or "spruce" in base: mat = 14
    elif "acacia" in base: mat = 7
    elif "log" in base or "wood" in base: mat = 15
    elif "plank" in base or "oak" in base or "birch" in base or "barrel" in base or "chest" in base or "beehive" in base or "jungle" in base: mat = 13
    elif "red_wool" in base or "red_concrete" in base: mat = 17
    elif "yellow_wool" in base or "yellow_concrete" in base: mat = 18
    elif "cyan_wool" in base or "cyan_concrete" in base or "blue_wool" in base or "light_blue" in base: mat = 19
    elif "white_wool" in base or "wool" in base: mat = 20
    elif "black" in base or ("gray_concrete" in base and "light" not in base and "powder" not in base) or "deepslate" in base or "obsidian" in base: mat = 21
    elif "light_gray" in base or "gray_concrete_powder" in base or "concrete" in base: mat = 22
    elif "quartz" in base: mat = 23
    elif "iron_bars" in base or "fence" in base or "chain" in base: mat = 31
    elif "iron" in base or "anvil" in base or "trapdoor" in base: mat = 24
    elif "leaves" in base: mat = 25
    elif "cactus" in base: mat = 26
    elif "sand" in base: mat = 27
    elif "dirt" in base or "gravel" in base or "podzol" in base: mat = 28
    elif "glowstone" in base or "lantern" in base or "sea_lantern" in base or "shroomlight" in base or "lamp" in base: mat = 29
    elif "glass" in base: mat = 30
    else: mat = 1

    # Shape (high 3 bits): 0=full, 1=bottom slab/stair/bed, 2=top slab/stair, 3=fence/bars/wall
    shape = 0
    if "slab" in base:
        if "type=double" in props: shape = 0
        elif "type=top" in props: shape = 2
        else: shape = 1
    elif "stairs" in base:
        shape = 2 if "half=top" in props else 1
    elif "bed" in base or "campfire" in base:
        shape = 1
    elif "trapdoor" in base:
        shape = 2 if "half=top" in props else 1
    elif "iron_bars" in base or "fence" in base or "_wall" in base:
        shape = 3

    return (mat & 0x1F) | ((shape & 7) << 5)


def write_omcv(path: str, sx: int, sy: int, sz: int, grid: bytearray, ox=0.0, oy=-1.0, oz=0.0, scale=1.0):
    runs = []
    n = len(grid)
    i = 0
    while i < n:
        val = grid[i]
        j = i + 1
        while j < n and grid[j] == val and (j - i) < 65535:
            j += 1
        runs.append((j - i, val))
        i = j
    os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
    with open(path, "wb") as fp:
        fp.write(b"OMCV")
        fp.write(struct.pack("<HHHffffI", sx, sy, sz, ox, oy, oz, scale, len(runs)))
        for run_len, bid in runs:
            fp.write(struct.pack("<HB", run_len, bid))
    return os.path.getsize(path)


def convert_schem(path: str, out_base: str, max_xz: int, max_y: int, theme: str,
                  spawns_t=None, spawns_ct=None, site_a=None, site_b=None):
    if out_base.endswith(".txt") or out_base.endswith(".omcv"):
        out_base = os.path.splitext(out_base)[0]
    raw = open(path, "rb").read()
    if raw[:2] == b"\x1f\x8b":
        raw = gzip.decompress(raw)
    root = NbtReader(raw).read_root()
    if "Schematic" in root and isinstance(root["Schematic"], dict):
        root = root["Schematic"]

    w, h, l = int(root.get("Width", 0)), int(root.get("Height", 0)), int(root.get("Length", 0))
    if w <= 0 or h <= 0 or l <= 0:
        raise ValueError("Invalid schematic dimensions")

    blocks_node = root.get("Blocks", root)
    palette = blocks_node.get("Palette", {})
    bdata = blocks_node.get("BlockData", blocks_node.get("Data", b""))
    inv_pal = {int(v): mc_block_to_omcv(k) for k, v in palette.items()}
    voxels = decode_varints(bdata, w * h * l)

    # Detect solid subterranean base floor (keep 1 layer below so recessed areas never leak sky)
    base_y = 0
    for y in range(min(h, 16)):
        solids = 0; samp = 0
        for z in range(0, l, max(1, l // 24)):
            for x in range(0, w, max(1, w // 24)):
                samp += 1
                idx = (y * l + z) * w + x
                if idx < len(voxels) and (inv_pal.get(voxels[idx], 0) & 0x1F) not in (0, 29, 30, 31):
                    solids += 1
        if samp > 0 and solids / samp > 0.72:
            base_y = y
    floor_y = max(0, base_y - 1)

    sx, sz = min(w, max_xz), min(l, max_xz)
    sy = min(h - floor_y, max_y)
    ox_step, oz_step = w / sx, l / sz
    omcv = bytearray(sx * sy * sz)
    for vy in range(sy):
        my = min(h - 1, floor_y + vy)
        for vz in range(sz):
            mz = min(l - 1, int(vz * oz_step))
            for vx in range(sx):
                mx = min(w - 1, int(vx * ox_step))
                idx = (my * l + mz) * w + mx
                b = inv_pal.get(voxels[idx], 0) if idx < len(voxels) else 0
                if vy == 0 and (b & 0x1F) == 0:
                    b = 1  # solid sub-floor bedrock
                omcv[(vy * sz + vz) * sx + vx] = b

    # Align voxel world neatly to 60x60 (120m x 120m) radar/nav grid
    gw, gh = 60, 60
    vscale = (gw * 2.0) / float(max(sx, sz))
    oy = -2.0 * vscale  # place main floor_y+1 surface near world y=0
    omcv_path = out_base + ".omcv"
    fsize = write_omcv(omcv_path, sx, sy, sz, omcv, 0.0, oy, 0.0, vscale)

    def cell_at(vx, vy, vz):
        if 0 <= vx < sx and 0 <= vy < sy and 0 <= vz < sz:
            return omcv[(vy * sz + vz) * sx + vx]
        return 1

    def is_solid_v(vx, vy, vz):
        c = cell_at(vx, vy, vz)
        return (c & 0x1F) != 0

    def can_stand_v(vx, vy, vz):
        if not (2 <= vx < sx - 2 and 1 <= vy < sy - 3 and 2 <= vz < sz - 2): return False
        if not is_solid_v(vx, vy - 1, vz): return False
        c0 = cell_at(vx, vy, vz)
        if (c0 & 0x1F) != 0 and ((c0 >> 5) & 7) != 1: return False
        if is_solid_v(vx, vy + 1, vz): return False
        if is_solid_v(vx, vy + 2, vz): return False
        return True

    # Extract largest 3D walkable component to render an ultra-clean 60x60 tactical radar map!
    vis = set(); best_comp = []
    for z0 in range(10, sz - 10, 3):
        for x0 in range(10, sx - 10, 3):
            for y0 in range(1, min(sy - 3, 18)):
                if (x0, y0, z0) in vis or not can_stand_v(x0, y0, z0): continue
                q = deque([(x0, y0, z0)]); vis.add((x0, y0, z0)); comp = []
                while q:
                    cx, cy, cz = q.popleft(); comp.append((cx, cy, cz))
                    for dx, dz in ((1,0),(-1,0),(0,1),(0,-1)):
                        nx, nz = cx + dx, cz + dz
                        for dy in (0, 1, -1):
                            ny = cy + dy
                            if (nx, ny, nz) not in vis and can_stand_v(nx, ny, nz):
                                if dy == 1 and is_solid_v(cx, cy + 2, cz): continue
                                vis.add((nx, ny, nz)); q.append((nx, ny, nz)); break
                if len(comp) > len(best_comp):
                    best_comp = comp

    walk_xz = {}
    for vx, vy, vz in best_comp:
        if (vx, vz) not in walk_xz or vy < walk_xz[(vx, vz)]:
            walk_xz[(vx, vz)] = vy

    # Build clean 60x60 radar .txt directly from the true 3D playable footprint!
    col_grid = [["#" for _ in range(gw)] for _ in range(gh)]
    for gz in range(1, gh - 1):
        for gx in range(1, gw - 1):
            wx0, wz0 = gx * 2.0, gz * 2.0
            vx0 = int(wx0 / vscale); vx1 = min(sx - 1, int((wx0 + 2.0) / vscale))
            vz0 = int(wz0 / vscale); vz1 = min(sz - 1, int((wz0 + 2.0) / vscale))
            found_y = -1; roofed = False
            for vz in range(max(0, vz0), vz1 + 1):
                for vx in range(max(0, vx0), vx1 + 1):
                    if (vx, vz) in walk_xz:
                        y_v = walk_xz[(vx, vz)]
                        if found_y < 0 or y_v < found_y: found_y = y_v
                        if any(is_solid_v(vx, yy, vz) for yy in range(y_v + 3, min(sy, y_v + 12))):
                            roofed = True
            if found_y >= 0:
                col_grid[gz][gx] = "g" if roofed else ("1" if found_y >= 5 else ".")

    def snap_walkable(vx, vy_abs, vz):
        # Snap a landmark slightly (<=3 blocks) onto a guaranteed clear cell inside the main 3D walkable component
        best = None; best_d = 999999
        vy_t = vy_abs - floor_y
        for x, y, z in best_comp:
            if abs(x - vx) > 6 or abs(z - vz) > 6: continue
            d = (x - vx) ** 2 + (z - vz) ** 2 + (y - vy_t) ** 2 * 4
            # Prefer spacious floor away from walls
            open4 = sum(1 for dx, dz in ((1,0),(-1,0),(0,1),(0,-1)) if (x + dx, z + dz) in walk_xz)
            d -= open4 * 2
            if d < best_d: best_d = d; best = (x, y + floor_y, z)
        return best if best else (vx, vy_abs, vz)

    def v2w(vx, vy_abs, vz):
        sx_p, sy_p, sz_p = snap_walkable(vx, vy_abs, vz)
        vy = sy_p - floor_y
        return ((sx_p + 0.5) * vscale, oy + vy * vscale, (sz_p + 0.5) * vscale)

    txt_path = out_base + ".txt"
    with open(txt_path, "w", encoding="utf-8", newline="\n") as fp:
        fp.write(f"@theme {theme}\n")
        if site_a:
            ax, ay, az = v2w(site_a[0], site_a[1], site_a[2])
            fp.write(f"@site_a_w {ax:.2f} {ay:.2f} {az:.2f} {site_a[3]:.2f}\n")
        if site_b:
            bx, by, bz = v2w(site_b[0], site_b[1], site_b[2])
            fp.write(f"@site_b_w {bx:.2f} {by:.2f} {bz:.2f} {site_b[3]:.2f}\n")
        for pt in (spawns_t or []):
            wx, wy, wz = v2w(pt[0], pt[1], pt[2])
            fp.write(f"@spawn_t_w {wx:.2f} {wy:.2f} {wz:.2f}\n")
        for pt in (spawns_ct or []):
            wx, wy, wz = v2w(pt[0], pt[1], pt[2])
            fp.write(f"@spawn_ct_w {wx:.2f} {wy:.2f} {wz:.2f}\n")
        for row in col_grid:
            fp.write("".join(row) + "\n")
    print(f"[import_schem] {path} ({w}x{h}x{l}, floor_y={floor_y}) -> {omcv_path} ({sx}x{sy}x{sz}, scale={vscale:.4f}, oy={oy:.2f}, {fsize/1024:.1f} KB) + {txt_path} (walk3d={len(best_comp)})")


def main():
    ap = argparse.ArgumentParser(description="Convert MC Java .schem into OpenMCFPS .omcv v2 + .txt")
    ap.add_argument("schem", help="Path to Sponge Schematic .schem file")
    ap.add_argument("--out", default="assets/maps/custom", help="Output base path (without ext)")
    ap.add_argument("--max-xz", type=int, default=160, help="Max XZ voxel size (<=192)")
    ap.add_argument("--max-y", type=int, default=36, help="Max Y voxel height (<=64)")
    ap.add_argument("--theme", default="sand", choices=["sand", "mirage", "ice", "arena"])
    args = ap.parse_args()
    convert_schem(args.schem, args.out, max(32, min(192, args.max_xz)), max(8, min(64, args.max_y)), args.theme)


if __name__ == "__main__":
    main()
