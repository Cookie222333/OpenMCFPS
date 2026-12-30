#!/usr/bin/env python3
"""Generate verified high-detail CS2-accurate Dust2 & Mirage maps + run 3D layered BFS check."""
import collections
import os

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
MAPS = os.path.join(ROOT, "assets", "maps")


class Grid:
    def __init__(self, w, h, fill="#"):
        self.w = w
        self.h = h
        self.g = [[fill for _ in range(w)] for _ in range(h)]
        self.directives = []

    def rect(self, x0, y0, x1, y1, ch):
        for y in range(max(1, y0), min(self.h - 1, y1 + 1)):
            for x in range(max(1, x0), min(self.w - 1, x1 + 1)):
                self.g[y][x] = ch

    def set(self, x, y, ch):
        if 1 <= x < self.w - 1 and 1 <= y < self.h - 1:
            self.g[y][x] = ch

    def hwall(self, x0, x1, y, ch="#"):
        self.rect(x0, y, x1, y, ch)

    def vwall(self, x, y0, y1, ch="#"):
        self.rect(x, y0, x, y1, ch)

    def ramp_y(self, x0, x1, y_start, heights):
        """Place horizontal rows of stairs/ramps starting at y_start moving +y."""
        for i, hch in enumerate(heights):
            self.rect(x0, y_start + i, x1, y_start + i, hch)

    def ramp_x(self, x_start, y0, y1, heights):
        """Place vertical columns of stairs/ramps starting at x_start moving +x."""
        for i, hch in enumerate(heights):
            self.rect(x_start + i, y0, x_start + i, y1, hch)

    def render(self):
        lines = list(self.directives)
        lines.extend("".join(row) for row in self.g)
        return "\n".join(lines) + "\n"


def cell_heights(ch):
    # Exact mirror of shared/map.c parse_map_text
    if ch == "#": return (5.4, 0.0, 0.0)
    if ch == "r": return (6.4, 0.0, 0.0)
    if ch == "P": return (5.4, 0.0, 0.0)
    if ch == "p": return (1.1, 0.0, 0.0)
    if ch == "=": return (1.4, 0.0, 0.0)
    if ch == "+": return (2.6, 0.0, 0.0)
    if ch == "x": return (1.2, 0.0, 0.0)
    if ch == "^": return (0.5, 0.0, 0.0)
    if ch == "D": return (3.6, 0.0, 0.0)
    if ch in "123456": return ((ord(ch) - ord("0")) * 0.5, 0.0, 0.0)
    if ch in ("T", "t"): return (0.0, 2.8, 5.4)
    if ch == "O": return (0.0, 2.6, 3.0)
    if ch == "W": return (1.1, 2.6, 5.4)
    if ch in ("V", "K"): return (1.2, 0.0, 0.0)
    return (0.0, 0.0, 0.0)


def walkable_step(g, x, y, from_y):
    if x <= 0 or y <= 0 or x >= g.w - 1 or y >= g.h - 1:
        return None
    low, cbot, ctop = cell_heights(g.g[y][x])
    if ctop > cbot and from_y + 0.62 >= ctop and ctop <= 3.6:
        return (ctop, 1)
    if low <= from_y + 0.62:
        if ctop > cbot and low + 1.80 > cbot:
            return None
        return (low, 0)
    return None


def verify_grid(name, g, checkpoints):
    """Verify full 3D layered BFS connectivity across all spawns and named landmarks."""
    spawns = []
    for d in g.directives:
        if d.startswith("@spawn_t ") or d.startswith("@spawn_ct "):
            parts = d.split()
            spawns.append((int(parts[1]), int(parts[2]), "T" if d.startswith("@spawn_t ") else "CT"))
    for y in range(g.h):
        for x in range(g.w):
            if g.g[y][x] in ("R", "M", "S"):
                spawns.append((x, y, g.g[y][x]))
    assert spawns, f"{name}: no spawns!"

    def bfs_from(sx, sy, slayer=0):
        low, cbot, ctop = cell_heights(g.g[sy][sx])
        sy_h = ctop if (slayer == 1 and ctop > cbot) else low
        vis = {(sx, sy, slayer): sy_h}
        q = collections.deque([(sx, sy, slayer, sy_h)])
        while q:
            cx, cy, cl, ch = q.popleft()
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = cx + dx, cy + dy
                res = walkable_step(g, nx, ny, ch)
                if res is None:
                    continue
                nh, nl = res
                if (nx, ny, nl) not in vis:
                    vis[(nx, ny, nl)] = nh
                    q.append((nx, ny, nl, nh))
        return vis

    vis0 = bfs_from(spawns[0][0], spawns[0][1], 0)
    for sx, sy, st in spawns:
        assert (sx, sy, 0) in vis0 or (sx, sy, 1) in vis0, f"{name}: spawn {st} at ({sx},{sy}) UNREACHABLE!"
    for label, cx, cy, req_layer in checkpoints:
        ok = (cx, cy, req_layer) in vis0 if req_layer is not None else ((cx, cy, 0) in vis0 or (cx, cy, 1) in vis0)
        assert ok, f"{name}: landmark '{label}' at ({cx},{cy},layer={req_layer}) UNREACHABLE!"
    print(f"[MAP VERIFY OK] {name}: {g.w}x{g.h}, {len(spawns)} spawns, {len(vis0)} reachable 3D nodes, all {len(checkpoints)} routes OPEN!")


def build_dust2():
    # Classic CS2 Dust2 (52x50, 104m x 100m):
    # North(low y)=A Site(East), CT Spawn(Center-North), B Site(West)
    # South(high y)=T Spawn(Center-South), Outside B(SW), Outside Long(SE)
    g = Grid(52, 50, "#")
    g.directives = [
        "@theme sand",
        "@site_a 42 7 6.4",
        "@site_b 8 8 6.4",
    ]

    # === 1. T SPAWN (South high terrace y=42..48, elevated platform 1.0m '2') ===
    g.rect(14, 42, 37, 48, "2")
    g.ramp_y(16, 22, 40, [".", "1"])       # West exit down toward Outside B Tunnels (y=41 is 0.5m, y=40 is 0m)
    g.ramp_y(24, 27, 40, [".", "1"])       # Suicide straight down to Mid!
    g.ramp_y(31, 36, 40, [".", "1"])       # East exit down toward Outside A Long
    # T Spawn cover & palms
    g.set(19, 45, "="); g.set(32, 45, "=")
    g.set(15, 47, "F"); g.set(36, 47, "F"); g.set(25, 47, "L")
    for x in (17, 21, 25, 29, 33):
        g.directives.append(f"@spawn_t {x} 46")  # 5 T Spawns standing cleanly on elevated terrace!

    # === 2. OUTSIDE B TUNNELS + UPPER & LOWER B TUNNELS (West lane) ===
    g.rect(4, 34, 22, 40, ".")             # Outside B courtyard
    g.set(7, 38, "C"); g.set(13, 36, "="); g.set(18, 38, "L")
    # Upper B Tunnels (wide roofed concrete tunnel heading north into B site)
    g.rect(4, 18, 12, 33, "t")
    g.rect(5, 19, 11, 32, "g")             # Keep tunnel interior open with ceiling arches
    for y in (20, 24, 28, 32):
        g.rect(4, y, 12, y, "t")           # Roofed tunnel beams overhead
    g.set(4, 25, "="); g.set(11, 29, "V"); g.set(6, 22, "L")
    # Upper Tunnels exit straight into B site (wide 5-cell choke!)
    g.rect(5, 15, 10, 18, "t")
    # Lower B Tunnels branch East -> connects cleanly to Mid!
    g.rect(12, 22, 20, 26, "t")
    g.rect(13, 23, 19, 25, "g")
    g.set(15, 24, "L")

    # === 3. B BOMBSITE (NW x=3..16, y=3..14) ===
    g.rect(3, 3, 16, 14, ".")
    # B Back Platform (elevated 1.0m '2' with smooth ramps)
    g.rect(3, 3, 9, 6, "2")
    g.rect(10, 3, 10, 6, "1")
    g.rect(3, 7, 9, 7, "1")
    # Classic B Site cover: Default double box, Big Box, B Car, Tunnel wall
    g.rect(8, 9, 9, 10, "=")               # B Default boxes
    g.set(11, 6, "+")                      # Tall double-stack crate
    g.set(14, 12, "K")                     # B Car cover
    g.set(4, 12, "="); g.set(13, 4, "C"); g.set(6, 4, "L")
    # East wall separating B Site from CT Mid: B Doors (wide) + B Window!
    g.vwall(17, 3, 15, "r")
    g.rect(17, 10, 17, 13, ".")            # B Doors passage
    g.set(17, 10, "D"); g.set(17, 13, "D") # Wooden double door leaves (2 cells clear inside!)
    g.rect(17, 5, 17, 6, "^")              # B Window (jumpable / walkable low sill 0.5m!)

    # === 4. MID + SUICIDE + XBOX + MID DOORS (Center x=20..30) ===
    g.rect(20, 27, 32, 39, ".")            # Top Mid & Suicide courtyard
    g.rect(23, 35, 28, 39, "g")            # Suicide lane looking directly north at Mid Doors
    g.set(22, 33, "C"); g.set(29, 32, "="); g.set(21, 30, "F")
    # Mid main lane descending north toward Mid Doors
    g.rect(20, 18, 30, 26, ".")
    g.set(25, 22, "x")                     # Iconic Mid XBOX crate (jumpable 1.2m)
    g.set(22, 20, "p")                     # Palm/Right-Mid cover parapet
    # Mid Double Doors (row 16-17, angled/slit sniper gap + wide walk-through!)
    g.hwall(18, 30, 16, "r")
    g.rect(22, 16, 27, 16, ".")
    g.set(22, 16, "D"); g.set(27, 16, "D") # Center 4-cell gap for clean sniper duel & rush!
    g.set(24, 15, "D")                     # Offset wooden door leaf creating classic CS Mid slit!

    # === 5. CT MID + CT SPAWN UNDERPASS BRIDGE (North-Center x=18..37, y=4..15) ===
    g.rect(18, 5, 36, 15, ".")             # Wide CT Mid & CT Spawn corridor
    g.set(20, 8, "="); g.set(26, 7, "C"); g.set(21, 13, "L")
    for x in (22, 24, 26, 28, 29):
        g.directives.append(f"@spawn_ct {x} 9") # 5 CT Spawns in wide open CT Spawn!

    # === 6. A SHORT / CATWALK OVERPASS (Elevated y=3.0m crossing ABOVE CT Spawn!) ===
    # Smooth stairs from Mid / Xbox side (col 28..31) up to Catwalk (y=3.0m = '6')!
    g.rect(29, 25, 32, 26, "1")            # 0.5m
    g.rect(29, 24, 32, 24, "2")            # 1.0m
    g.rect(29, 23, 32, 23, "3")            # 1.5m
    g.rect(29, 22, 32, 22, "4")            # 2.0m
    g.rect(29, 21, 32, 21, "5")            # 2.5m
    g.rect(29, 15, 33, 20, "6")            # Catwalk elevated terrace (3.0m) overlooking Mid!
    # Iconic A-Short OVERPASS BRIDGE spanning directly across CT Spawn (y=9..14)!
    # Underpass y=0..2.6m lets CTs walk freely under; overpass y=3.0m lets players push A Short!
    g.rect(31, 9, 34, 14, "O")
    # Short stairs descending smoothly from Catwalk (3.0m) onto A Site Platform (1.5m = '3')!
    g.rect(31, 6, 35, 8, "5")              # 2.5m
    g.rect(36, 6, 36, 8, "4")              # 2.0m -> steps directly onto A Site '3' (1.5m)!

    # === 7. OUTSIDE A LONG + LONG DOORS + A LONG + PIT (East lane x=34..50) ===
    g.rect(33, 34, 48, 40, ".")            # Outside Long courtyard
    g.set(38, 37, "C"); g.set(44, 38, "="); g.set(47, 36, "L")
    # Long Doors house (roofed concrete room with double doors into A Long)
    g.rect(38, 28, 47, 33, "t")
    g.rect(39, 29, 46, 32, "g")
    g.hwall(38, 47, 33, "r")
    g.rect(40, 33, 44, 33, ".")            # South entry to Long House
    g.set(40, 33, "D"); g.set(44, 33, "D")
    g.hwall(38, 47, 28, "r")
    g.rect(41, 28, 45, 28, ".")            # North Long Doors exit onto A Long!
    g.set(41, 28, "D"); g.set(45, 28, "D")
    # Wide A Long straightaway (x=38..50, y=13..27)
    g.rect(38, 13, 50, 27, ".")
    # Sunken-feel A Pit pocket (SE corner of A Long with ramp & parapet lip!)
    g.rect(46, 22, 50, 27, "g")
    g.set(45, 24, "1"); g.set(45, 25, "1") # Pit ramp lip
    g.set(45, 22, "p"); g.set(45, 23, "p") # Pit cover head-glitch wall
    # A Long landmarks: Blue/Long Corner Crate + A Car + Palm!
    g.set(39, 23, "+")                     # Long corner tall box
    g.set(48, 16, "K")                     # Iconic A Long Car
    g.set(41, 18, "="); g.set(49, 20, "F"); g.set(39, 15, "L")
    # CT Spawn East connector -> A Ramp / A Long (passing freely under A Short!)
    g.rect(35, 11, 39, 14, ".")

    # === 8. A BOMBSITE PLATFORM + A RAMP + GOOSE (NE x=37..50, y=3..12) ===
    # Smooth A Ramp ascending from A Long/CT (0m) up to A Site Platform (1.5m = '3')
    g.rect(39, 12, 48, 12, "1")            # 0.5m
    g.rect(39, 11, 48, 11, "2")            # 1.0m
    g.rect(37, 3, 49, 10, "3")             # Elevated A Site Platform (1.5m) + Goose!
    # A Site tactical cover boxes (Default + Double Stack + Goose corner)
    g.set(41, 6, "+")                      # Tall A Site crates (actually sits on y=0, step around)
    g.set(45, 6, "4")                      # Raised crate cover on A Site (2.0m = 0.5m above site)
    g.set(46, 6, "5")                      # High cover block on A Site (2.5m)
    g.set(40, 8, "5")                      # A Default plant cover block
    g.set(48, 4, "L"); g.set(39, 4, "C")

    # Verify EVERY critical tactical lane is 100% open & walkable!
    verify_grid("dust2", g, [
        ("T Spawn", 25, 46, 0),
        ("Suicide", 25, 36, 0),
        ("Outside B", 10, 37, 0),
        ("Upper B Tunnels", 8, 25, 0),
        ("Lower B Tunnels", 16, 24, 0),
        ("B Site", 8, 8, 0),
        ("B Platform", 5, 5, 0),
        ("B Doors", 17, 11, 0),
        ("B Window", 17, 5, 0),
        ("Mid Doors", 25, 16, 0),
        ("CT Mid", 22, 10, 0),
        ("CT Spawn", 24, 9, 0),
        ("CT Underpass Bridge", 32, 12, 0),
        ("A Short Overpass Bridge", 32, 12, 1),
        ("Catwalk High", 31, 18, 0),
        ("Outside Long", 40, 36, 0),
        ("Long Doors", 43, 28, 0),
        ("A Long", 44, 20, 0),
        ("A Pit", 48, 25, 0),
        ("A Ramp", 43, 11, 0),
        ("A Site Platform", 42, 7, 0),
        ("A Goose", 47, 4, 0),
    ])
    return g


def build_mirage():
    # Classic CS2 Mirage (52x50, 104m x 100m):
    # North(low y)=B Site(West), Market, CT Spawn(North-Center), A Site(East)
    # South(high y)=T Spawn(South-East/Center), Back Alley(SW), A Ramp & Palace(East)
    g = Grid(52, 50, "#")
    g.directives = [
        "@theme mirage",
        "@site_a 40 9 6.2",
        "@site_b 9 8 6.2",
    ]

    # === 1. T SPAWN (South-Center/East x=22..44, y=41..48) ===
    g.rect(22, 41, 44, 48, ".")
    g.set(24, 46, "C"); g.set(42, 46, "F"); g.set(33, 47, "L")
    for x in (26, 29, 32, 35, 38):
        g.set(x, 45, "R")                  # 5 T Spawns

    # === 2. A RAMP + PALACE (East flank -> A Site) ===
    # A Ramp corridor (x=37..42, y=20..40)
    g.rect(37, 20, 42, 40, "g")
    g.rect(37, 22, 42, 24, "t")            # Arched Ramp ceiling entrance
    g.set(38, 32, "="); g.set(41, 27, "L")
    # Palace elevated corridor (x=45..50, y=15..44, elevated 1.5m '3' with smooth stairs!)
    g.rect(45, 38, 49, 44, ".")
    g.ramp_y(45, 49, 35, ["3", "2", "1"])  # Climb North from T Spawn into Palace (1.5m)!
    g.rect(45, 16, 50, 34, "3")            # Palace marble hall (1.5m)
    g.set(46, 29, "P"); g.set(49, 25, "P"); g.set(46, 21, "P") # Palace pillars
    g.set(48, 31, "L"); g.set(48, 19, "L")
    # Palace Balcony exit stepping down onto A Site!
    g.rect(45, 14, 48, 15, "2")
    g.rect(45, 13, 48, 13, "1")

    # === 3. A BOMBSITE (NE x=33..49, y=4..19) ===
    g.rect(33, 4, 49, 19, ".")
    g.set(39, 18, "x")                     # Tetris crate outside A Ramp
    g.set(37, 15, "="); g.set(38, 15, "=") # Sandwich / Stairs cover
    g.rect(41, 10, 42, 11, "=")            # A Default / Triple Boxes
    g.set(45, 8, "+")                      # Firebox tall crate
    g.set(48, 6, "C"); g.set(36, 6, "F"); g.set(43, 5, "L")
    # Jungle / Stairs west of A Site linking cleanly to Connector & CT Spawn
    g.rect(29, 7, 34, 14, ".")
    g.rect(33, 13, 34, 14, "1")            # Stairs slight elevation

    # === 4. TOP MID + MID COURTYARD + CONNECTOR + UNDERPASS + WINDOW ===
    g.rect(22, 30, 34, 40, ".")            # Top Mid
    g.set(27, 34, "="); g.set(28, 34, "=") # Mid Boxes cover
    g.set(32, 36, "C"); g.set(23, 37, "F")
    g.rect(18, 17, 31, 29, ".")            # Open Mid courtyard
    g.set(23, 24, "=")                     # Mid center crate
    # Connector (links Mid directly into A Site/Jungle!)
    g.rect(31, 15, 35, 22, "g")
    g.rect(32, 18, 34, 19, "t")            # Arch overhead
    # Sniper's Nest / VIP Window (North Mid overlooking straight down Mid!)
    g.rect(22, 11, 27, 15, "2")            # Elevated 1.0m VIP nest
    g.rect(23, 16, 26, 16, "1")            # Window ledge (walkable/jumpable!)
    g.rect(22, 10, 27, 10, "1")            # Rear steps down to CT Spawn / Jungle
    # Underpass (West off Mid -> connects under to B Apartments!)
    g.rect(11, 21, 18, 25, "t")
    g.rect(12, 22, 17, 24, "g")
    g.set(14, 23, "L")

    # === 5. CT SPAWN + MARKET (North x=18..34, y=3..10) ===
    g.rect(18, 3, 34, 10, ".")
    g.set(20, 6, "="); g.set(32, 4, "C")
    for x in (23, 25, 27, 29, 31):
        g.set(x, 5, "M")                   # 5 CT Spawns
    # B Short / Catwalk linking Mid/VIP to B Site!
    g.rect(14, 13, 21, 16, ".")
    g.set(17, 14, "p")                     # Catwalk short parapet
    # Market / Kitchen (CT rotation room behind B Site: Door + Window!)
    g.rect(15, 4, 20, 11, "g")
    g.vwall(15, 4, 11, "r")
    g.rect(15, 9, 15, 10, ".")             # Market Door into B Site
    g.rect(15, 5, 15, 6, "^")              # Market Window into B Site (0.5m sill!)

    # === 6. BACK ALLEY + B APARTMENTS + B SITE (West x=3..14) ===
    g.rect(4, 35, 21, 46, ".")             # T Back Alley to B Apps
    g.set(9, 42, "C"); g.set(15, 40, "="); g.set(6, 44, "F")
    # B Apartments indoor hall (x=3..11, y=15..34)
    g.rect(3, 15, 11, 34, "t")
    g.rect(4, 16, 10, 33, "g")
    for y in (18, 23, 28, 33):
        g.rect(3, y, 11, y, "t")           # Indoor beams
    g.set(5, 26, "="); g.set(9, 20, "L")
    # Apartments balcony exit into B Site (wide jump-out/walk-out!)
    g.rect(4, 13, 10, 15, ".")
    # B Bombsite (NW x=3..14, y=3..13)
    g.rect(3, 3, 14, 13, ".")
    g.rect(7, 6, 10, 9, "1")               # Slightly raised B Site default platform
    g.set(8, 7, "+")                       # Central B Site pillar/box
    g.set(5, 11, "K")                      # Iconic B Van facing Apartments!
    g.set(4, 5, "="); g.set(12, 4, "C"); g.set(12, 11, "L")

    verify_grid("mirage", g, [
        ("T Spawn", 32, 45, 0),
        ("A Ramp", 39, 28, 0),
        ("A Palace High", 47, 24, 0),
        ("A Site", 40, 9, 0),
        ("Jungle", 31, 10, 0),
        ("Connector", 33, 18, 0),
        ("Top Mid", 28, 35, 0),
        ("Mid", 24, 22, 0),
        ("VIP Window", 25, 13, 0),
        ("Underpass", 15, 23, 0),
        ("B Short / Cat", 17, 15, 0),
        ("Back Alley", 10, 40, 0),
        ("B Apartments", 7, 24, 0),
        ("B Site", 9, 8, 0),
        ("Market", 17, 8, 0),
        ("CT Spawn", 27, 5, 0),
    ])
    return g


def main():
    os.makedirs(MAPS, exist_ok=True)
    for name, fn in (("dust2", build_dust2), ("mirage", build_mirage)):
        g = fn()
        out = os.path.join(MAPS, f"{name}.txt")
        with open(out, "w", encoding="utf-8", newline="\n") as f:
            f.write(g.render())
        print(f"Wrote {out}")


if __name__ == "__main__":
    main()
