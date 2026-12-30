#!/usr/bin/env python3
"""OpenMCFPS v4 map generator: ONLY two hyper-crafted maps:
1) dust2.txt     (60x60 = 120m x 120m) — faithful CS2 de_dust2 proportions, lanes, elevations & landmarks
2) aim_botz.txt  (40x40 = 80m x 80m)   — faithful CS2 Aim_Botz 360-degree training hub & peek walls
"""
import os

OUT_DIR = os.path.join(os.path.dirname(os.path.dirname(__file__)), "assets", "maps")


def make_grid(w, h, fill="#"):
    return [[fill for _ in range(w)] for _ in range(h)]


def rect(g, x0, z0, x1, z1, ch="."):
    h, w = len(g), len(g[0])
    for z in range(max(1, z0), min(h - 1, z1 + 1)):
        for x in range(max(1, x0), min(w - 1, x1 + 1)):
            g[z][x] = ch


def save_map(name, theme, g, directives):
    os.makedirs(OUT_DIR, exist_ok=True)
    path = os.path.join(OUT_DIR, f"{name}.txt")
    with open(path, "w", encoding="utf-8", newline="\n") as fp:
        fp.write(f"@theme {theme}\n")
        for d in directives:
            fp.write(d + "\n")
        for row in g:
            fp.write("".join(row) + "\n")
    print(f"[gen_maps_v4] wrote {path} ({len(g[0])}x{len(g)})")


def build_dust2():
    # Coordinates (x=West..East 0..59, z=North..South 0..59)
    # West = B Bombsite & Upper/Lower B Tunnels
    # Mid  = Suicide -> Top Mid -> Xbox -> Mid Doors -> CT Mid
    # East = A Long Doors -> A Long -> A Pit -> A Cross -> A Site
    # North = CT Spawn (elevator/ramp to A, CT Mid to B)
    # South = T Spawn (raised T-Plat sloping to Outside Tuns, Suicide & Outside Long)
    W, H = 60, 60
    g = make_grid(W, H, "#")

    # ---- 1. T SPAWN & T-PLAT (South) ----
    rect(g, 14, 51, 44, 56, ".")        # Wide T Spawn courtyard
    rect(g, 17, 53, 39, 55, "2")        # Raised T-Plat overlook (1.0m)
    rect(g, 15, 53, 16, 55, "1")        # West ramp down to Outside Tuns
    rect(g, 40, 53, 41, 55, "1")        # East ramp down to Outside Long
    rect(g, 24, 52, 32, 52, "1")        # Front edge ramp toward Suicide
    # Decorative palm & canopy on T side
    g[54][43] = "F"; g[52][14] = "C"; g[55][28] = "L"

    # ---- 2. OUTSIDE TUNNELS -> UPPER B TUNNELS (West-South) ----
    rect(g, 5, 45, 19, 51, ".")         # Outside B Tunnels plaza
    rect(g, 6, 46, 8, 47, "+")          # Cover box outside B tuns
    g[48][13] = "V"; g[50][8] = "F"
    # Upper B Tunnels (covered brick tunnel roof 'T', indoor concrete floor 'g')
    rect(g, 4, 30, 12, 44, "T")         # Main Upper B Tunnel corridor
    rect(g, 5, 31, 11, 43, "T")
    rect(g, 4, 39, 10, 42, "T")         # Interior pillar pocket
    g[36][6] = "#"; g[36][7] = "#"      # Classic B tunnel divider corner
    g[33][10] = "g"; g[41][5] = "g"
    # Tunnel exit throat into B Site ("Close")
    rect(g, 6, 23, 10, 29, "T")
    rect(g, 5, 21, 11, 22, "g")         # Exit opening to B Site

    # ---- 3. LOWER B TUNNELS (connects Upper B Tuns <-> Mid) ----
    rect(g, 13, 30, 23, 35, "T")        # Lower Tuns covered hallway
    rect(g, 19, 25, 24, 30, "g")        # Steps rising to Mid Doors side
    rect(g, 20, 28, 23, 29, "1")
    rect(g, 22, 24, 24, 27, ".")        # Open pocket outside Lower Tuns into Mid

    # ---- 4. B BOMBSITE (West-North) ----
    rect(g, 3, 5, 18, 20, ".")          # Main B bombsite floor
    rect(g, 3, 5, 18, 9, "1")           # Back Plat (elevated ledge)
    rect(g, 3, 10, 18, 10, ".")
    rect(g, 6, 10, 9, 10, ".")          # Smooth access to Back Plat
    # B Site iconic props: Big Box, B Car, Double Stack, Site B area
    rect(g, 8, 13, 10, 15, "+")         # Big Box / default cover
    rect(g, 12, 16, 13, 17, "=")        # Low plant box
    rect(g, 5, 16, 6, 17, "=")          # Close tunnel corner box
    g[11][16] = "K"                     # B Car (north-east corner overlooking tuns!)
    rect(g, 14, 11, 16, 12, "b")        # Bomb Site B pad
    rect(g, 10, 11, 13, 12, "b")
    g[7][11] = "L"; g[18][4] = "V"; g[18][15] = "C"
    # B Window (north-east elevated sniper cutout -> CT Mid)
    rect(g, 19, 8, 21, 10, "W")         # Waist-high B Window wall
    rect(g, 19, 11, 21, 12, ".")        # Jumpable step onto window side
    # B Doors (double wooden doors linking B Site -> CT Mid)
    rect(g, 19, 15, 22, 19, ".")        # B Doors corridor
    g[16][20] = "D"; g[18][20] = "D"    # Iconic gap between double doors!

    # ---- 5. MID LANE (Suicide -> Top Mid -> Xbox -> Mid Doors -> CT Mid) ----
    rect(g, 26, 39, 30, 50, ".")        # Suicide straight lane (T Spawn <-> Mid Doors view!)
    rect(g, 26, 48, 30, 50, "1")        # Sloped lip from T Spawn
    rect(g, 23, 32, 34, 41, ".")        # Top Mid plaza
    rect(g, 24, 34, 25, 36, "=")        # Top Mid left crate
    rect(g, 27, 29, 29, 31, "x")        # Iconic XBOX (boost crate for Catwalk jump!)
    rect(g, 23, 19, 33, 31, ".")        # T-Mid lane
    # Mid Doors (divider between T-Mid & CT-Mid with sniper gap)
    rect(g, 23, 21, 33, 22, "#")
    rect(g, 26, 21, 27, 22, ".")        # Mid Doors opening
    rect(g, 29, 21, 30, 22, ".")        # Mid Doors opening (right peek!)
    g[21][28] = "D"; g[22][28] = "D"    # Central wooden door leaf
    g[21][25] = "D"; g[22][31] = "D"
    # CT Mid & underpass to B Doors / CT Spawn
    rect(g, 23, 7, 36, 20, ".")         # CT Mid courtyard
    rect(g, 22, 14, 24, 18, ".")        # Connect CT Mid <-> B Doors
    rect(g, 22, 8, 24, 10, ".")         # Connect CT Mid <-> B Window outside

    # ---- 6. A SHORT / CATWALK (Elevated staircase + Overpass bridge -> A Site!) ----
    rect(g, 30, 29, 37, 35, ".")        # Lower Catwalk entrance beside Xbox
    # Smooth rising staircase (0.5m -> 1.0m -> 1.5m -> 2.0m -> 2.5m)
    rect(g, 31, 27, 35, 28, "1")
    rect(g, 31, 25, 35, 26, "2")
    rect(g, 31, 23, 35, 24, "3")
    rect(g, 31, 21, 35, 22, "4")
    rect(g, 31, 19, 35, 20, "5")        # Catwalk turn platform (2.5m)
    # Iconic elevated Catwalk/Short overpass crossing above CT Mid edge (walkable at 3.0m, clear underneath!)
    rect(g, 34, 13, 38, 18, "O")        # Overpass walkway (underpass y=0..2.6m clear)
    rect(g, 35, 19, 38, 20, "5")        # Step up to overpass level
    rect(g, 39, 13, 42, 18, "5")        # A Short balcony landing (2.5m)
    rect(g, 40, 12, 42, 12, "3")        # Stairs down into A Site!

    # ---- 7. CT SPAWN & CT RAMP / ELEVATOR (North) ----
    rect(g, 27, 3, 42, 10, ".")         # CT Spawn wide yard
    rect(g, 36, 7, 45, 12, ".")         # CT Mid -> CT Ramp / Elevator lane
    rect(g, 43, 8, 46, 11, "1")         # Gentle ramp toward A Site
    g[4][34] = "C"; g[6][40] = "L"; g[9][28] = "V"

    # ---- 8. OUTSIDE LONG -> LONG DOORS -> A LONG -> A PIT -> A SITE (East) ----
    rect(g, 41, 46, 52, 54, ".")        # Outside Long approach from T Spawn
    rect(g, 47, 42, 53, 47, "T")        # Long Doors indoor stone house!
    rect(g, 48, 41, 52, 41, ".")        # Doors exit toward A Long
    g[42][47] = "D"; g[46][51] = "D"    # Iconic wooden double gates
    g[44][50] = "g"
    # Wide A Long straightaway
    rect(g, 46, 18, 56, 40, ".")
    # A Pit (recessed depression on far east-south side with cover ramp)
    rect(g, 52, 34, 56, 39, "1")        # Pit raised lip overlooking Long
    rect(g, 53, 35, 55, 38, ".")        # Deep pit interior behind parapet
    # Blue Dumpster / A Car near top of Long
    rect(g, 47, 25, 48, 27, "+")        # Long Blue crate
    g[22][54] = "K"                     # A Car at top of Long!
    rect(g, 50, 29, 51, 30, "=")        # Side cover box
    # A Cross (Long Corner -> CT Ramp / A Site)
    rect(g, 43, 12, 54, 19, ".")        # Wide A Cross intersection
    # A Bombsite Platform (elevated plateau!)
    rect(g, 42, 5, 53, 11, ".")         # A Site main platform
    rect(g, 44, 6, 49, 10, "a")         # Bomb Site A planting zone
    rect(g, 46, 8, 47, 9, "+")          # Iconic A Default double box
    rect(g, 51, 7, 52, 8, "=")          # Goose / corner stack
    rect(g, 49, 5, 50, 5, "=")          # Ninja cover box
    rect(g, 42, 9, 43, 10, "1")         # A Ramp step up
    g[5][53] = "L"; g[11][55] = "F"; g[17][47] = "C"; g[32][46] = "F"

    # Outer border solid seal
    for x in range(W):
        g[0][x] = "#"; g[H - 1][x] = "#"
    for z in range(H):
        g[z][0] = "#"; g[z][W - 1] = "#"

    # Clear sightlines & decorative trim along tall walls around A & B
    directives = [
        "@site_a 44.5 7.5 5.6",
        "@site_b 13.0 11.5 5.4",
        "@spawn_t 21.0 54.0",
        "@spawn_t 25.0 54.0",
        "@spawn_t 29.0 54.0",
        "@spawn_t 33.0 54.0",
        "@spawn_t 37.0 54.0",
        "@spawn_ct 29.0 5.0",
        "@spawn_ct 32.0 5.0",
        "@spawn_ct 35.0 5.0",
        "@spawn_ct 38.0 5.0",
        "@spawn_ct 41.0 5.0",
    ]
    save_map("dust2", "sand", g, directives)


def build_aim_botz():
    # Faithful CS2 Aim_Botz style 40x40 (80m x 80m) 360-degree training hub!
    # Center raised square platform (16..23, 16..23) surrounded by clear sightlines & optional peek walls
    W, H = 40, 40
    g = make_grid(W, H, ".")

    # Outer tactical boundary walls with clean trim pillars
    for x in range(W):
        g[0][x] = "r" if (x % 4 == 0) else "#"
        g[H - 1][x] = "r" if (x % 4 == 0) else "#"
    for z in range(H):
        g[z][0] = "r" if (z % 4 == 0) else "#"
        g[z][W - 1] = "r" if (z % 4 == 0) else "#"

    # Inner concrete practice arena ring
    rect(g, 5, 5, 34, 34, "g")
    # Center raised Aim_Botz hub platform (smooth 0.5m step edge + flat top)
    rect(g, 15, 15, 24, 24, "1")
    rect(g, 16, 16, 23, 23, ".")
    # Four minimal corner jiggle-peek pillars (low disruption, great for peek drills!)
    for px, pz in [(14, 14), (25, 14), (14, 25), (25, 25)]:
        g[pz][px] = "P"
    # Optional waist-high head-glitch/counter-strafe practice boxes at perimeter
    for bx, bz in [(10, 19), (10, 20), (29, 19), (29, 20), (19, 10), (20, 10), (19, 29), (20, 29)]:
        g[bz][bx] = "="
    # Corner accent lights
    for lx, lz in [(4, 4), (35, 4), (4, 35), (35, 35)]:
        g[lz][lx] = "L"

    # Central player spawn facing North bot lane (all spawns on clear flat ground!)
    directives = [
        "@spawn_t 19.5 19.5",
        "@spawn_ct 19.5 12.5",
        "@spawn_ct 12.5 12.5",
        "@spawn_ct 26.5 12.5",
        "@spawn_ct 12.5 19.5",
        "@spawn_ct 26.5 19.5",
        "@spawn_ct 12.5 26.5",
        "@spawn_ct 26.5 26.5",
        "@spawn_ct 19.5 26.5",
    ]
    save_map("aim_botz", "arena", g, directives)


if __name__ == "__main__":
    build_dust2()
    build_aim_botz()
