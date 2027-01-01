# OpenMCFPS — agent rules (keep this file <=100 lines)

Cross-platform 3D multiplayer MC-style tactical FPS (v8.0 Unified 3D Voxel). C99 + raylib 5.5 + ENet 1.3.18. Win/macOS/Linux.
Budgets: client <=3 MB (~1.50 MB), server <=1 MB (~283 KB), zip <=10 MB (~2.31 MB), native HD OpenGL 3.3, <=30 KB/s.

## Token & coding rules (MUST follow)
- NEVER read `build/`, `_deps/`, or fetched library sources. Check `.h` only if unsure.
- Read our `.h` files first; open a `.c` only when changing it.
- Keep EVERY `.c` <=300 lines; split modules instead of growing files.
- Always plan and explain steps in Chinese (用户要求每步思考规划均使用中文).
- Build with `./build.ps1` (Win) or `./build.sh` (mac/Linux) -> errors + "BUILD OK".
- Test with `tools/smoke_test.ps1` or `.sh` -> "SMOKE PASS" (BFS/MC-balance + 10p Dust2 & Aim_Botz + sizes).
- Inspect UI/models/skins/maps with `tinyfps --viewer menu|buy|host|settings|skin|hud|fp|reload|ads|sniper|knife|knife_insp|util|map <arg> --shot <png>`.
- Keep `raylib.h`, `enet.h`, and `windows.h` in separate translation units (macro clashes).
- No Mojang/Valve copyrighted assets bundled; skins fetched via official public API at runtime (`cache/skins/`).
- Update this file when architecture, protocol, or layout changes (stay <=100 lines).

## Layout
```
shared/          C99 only (NO raylib.h; only netutil.h includes enet.h)
  protocol.h     wire format v8: 36-item CS2 arsenal, $800 economy, 4-slot utility(+Molotov), 8s DM prot, last_sw_seq ack
  netutil.h      net_send() helper over ENet
  voxel_col.h/.c shared 3D .omcv voxel collision (slabs/stairs/fences/beds/water), step-up & 3D DDA raycast
  physics.h/.c   shared Fluid & Rigid-Body physics (water buoyancy/swim/edge-hop, MLG cushion, nade fluid & blast impulse)
  map.h/.c       Map v3 + 3D world @spawn_*_w/@site_*_w + 3D voxel BFS verify (Dust2 & Aim_Botz)
  sim.h/.c       30 Hz FPS physics, CS counter-strafe (2.6x brake accel), crouch, pistol-round 255 primary
  weapons.h/.c   36 items (AWP armored 1-tap chest=109; AK helm_hs=60), MC big-head balanced dmg
  raycast.h/.c   two-slab 2D DDA map raycast + 4-zone MC hitboxes (head/chest/stomach/leg)
server/          authoritative 30 Hz server -> tinyfps_server (and embedded in client)
  srv_state.h    server state (match, round freeze/live/end, money/loss streak, armor, nades, bomb)
  economy.h/.c   CS2 economy ($800 start, $16k cap, 4-slot nade cap: flash<=2/others<=1, 8s DM spawn prot)
  nades.h/.c     3D bouncing HE(LOS)/Flash/Smoke(LOS block)/Molotov(7s fire), blind, 15s smoke clouds
  lag_comp.h/.c  32-tick position history ring buffer (<=266 ms hitscan rewind)
  nav.h/.c       grid A* pathfinder (stairs/bridges/tunnels)
  bot_ai.h/.c    A* Bomb Defusal bots (plant/defuse/pickup/counter-strafe crouch peek)
  bomb_ops.c     C4 drop/pickup/plant/defuse & FFA/TDM pickups
  combat.h/.c    36 items, sequence-acked switch, spawn-prot immunity, DM siphon (+15/+30 HP), lag-comp hitscan
  srv_net.h/.c   ENet events, v8 HELLO/WELCOME/BUY_ITEM/THROW_NADE/SWITCH_WEAP/snapshots
  plugin_api.h, plugin_host.h/.c, plugin_bridge.c  C ABI v1 dynamic server plugin host (.dll/.so/.dylib)
  game_server.h/.c  round lifecycle, economy payouts, human-priority C4 carrier, halftime swap, tx KB/s
  server_thread.h/.c  Win32/pthread wrapper for in-client "Host Match"
  server_main.c  standalone CLI (--port --ticks --bind --map --mode --bots --limit)
client/          raylib 5.5 game -> tinyfps
  win_ime.h/.c   Win32 PerMonitorV2 DPI + gameplay IME isolation + native image picker (isolated from raylib.h)
  display.h/.c   native-res borderless fullscreen (F11/Alt+Enter), unlocked FPS (no 120 cap/VSync), 1:1 mouse
  config.h/.c    openmcfps.ini (quality 0..4, shadow_strength/size, sky_style 0..5, CrosshairCfg)
  custom_map.h/.c  in-game drag-and-drop & picker custom .omcv/.txt map importer + registry
  lang.h/.c      zh-CN (default) / en-US UI & 36-item CS2 weapon table
  font_ui.h/.c   high-res anti-aliased Noto Sans SC (SIL OFL) trilinear font renderer
  app_paths.h/.c locate bundled assets when the client or editor starts outside its installation directory
  weather.h/.c   6 real dynamic MC weathers & day-night sun/moon orbit, lightning flashes, 3D rain & falling snow
  shader_water.h/.c  GLSL 330 animated liquid water shader (3-wave ripples, Fresnel sky reflection, caustics)
  shader_world.h/.c  GLSL 330 real 2048px hardware Shadow Map + 3x3 PCF soft shadows (zero grid acne, 150+ FPS)
  ui_core.h/.c   CozyUI+ (GPLv3, Fogg05) 9-slice UI toolkit + hover/tab/click SFX + carved-stone OpenMCFPS logo
  menu.h, ui_main.c, ui_lobby.c, ui_buy.c, ui_skin.c, ui_settings.c  5-tab CS2 shop, custom avatar & toggles
  panorama.h/.c  procedural 360° Ice Caves skybox + frost particles
  mc_http.h/.c, mc_skin.h/.c  official Mojang/Microsoft skin/cape fetcher (auto-proxy + retry)
  avatar.h/.c    custom local PNG/JPG avatar OR sharp MC face+hat crop + tactical frames
  mc_model.h/.c  enhanced Mo' Bends articulated limbs (category hold poses, breathing, hip bounce/roll, 14° stance)
  voxel_mesh.h/.c  1024x1024 (512/256) PBR gun atlas + rail teeth/vents/detail==7 serrations
  gun_defs.h, gun_defs_a.c, gun_defs_b.c, gun_defs_c.c  36 detailed CS2 weapons & C4 (<=96 boxes/gun)
  gun_inspect.h/.c  C2 quintic multi-stage CS2 inspect animations (gun-only pistol spin, zero right-jerk)
  gun_models.h/.c  3D pinpoint optic, non-linear 1s 3-turn knife draw, per-category gun draw flourishes, rapid slash
  nade_models.h/.c detailed 3D voxel grenades (HE/Flash/Smoke/Molotov flame), 1P held [5-8] throw & world spin
  textures.h/.c  lazy quality-scaled architectural textures (Low=128, Med=256, High=512, Ultra=512+pseudo-RTX)
  voxel_map.h/.c  compact .omcv/.omc3 1m voxel renderer (2048-block 1024x512 atlas, 10 shapes, corner AO)
  mc_inflate.h/.c, mc_jar.h/.c, mc_jar_zip.c  runtime local MC .jar ZIP/DEFLATE loader (all 1300+ MC blocks, zero bundled Mojang assets)
  map_skyline.h/.c  Dust2 desert city domes/minarets/arches/bazaar beams & Aim_Botz skylight trusses/rings
  map_props.h/.c, map_mesh.h/.c  batched normal-lit map mesh (.omcv preferred) + dynamic site markers & live rebuild
  audio.h/.c     50 gun/SFX WAVs + CozyUI+ original click/switch/hover OGGs
  gc_offline.h/.c  Aim_Botz 360° training hub (8 MC bots, [K] move, [L] armor, [J] dist)
  net_client.h/.c, remote_interp.h/.c, fx.h/.c, game_client.h/.c, spectator.h/.c (1P/3P/Free-Roam spec + HUD)
  render.h/.c    clean direct HD rendering (no motion blur), anti-wallhack names, volumetric smoke/fire
  hud_optics.h/.c, hud_icons.h/.c, hud.h/.c  CS2 top avatars, pure-icon bottom-right [1-4]/[5-8] stack, translucent HP
  viewer.h/.c    1600x900 offline PNG QA renderer
  main.c         native display + IME loop, F11 fullscreen, 1-4/5-8/Q/G/E/B/F/K/L/J/RMB inputs
editor/          standalone CozyUI+ Developer Map Editor -> tinyfps_editor (~1.05 MB)
  editor_proj.h/.c Project Hub homepage (Create New + Recent Projects history in editor_projects.ini, no built-in maps)
  editor_io.h/.c mutable OMCV/OMC3 RLE load/save, flat-map generator, .txt markers + radar regen, 3D DDA raycast
  editor_ops.h/.c 32-step undo/redo stack, WorldEdit box fill/walls/clear, marker removal & exports/<map>/ pack exporter
  editor_ui.h/.c CozyUI+ toolbar, 1300+ MC browser, 10-slot hotbar(slot 10=Selection Wand), ESC menu, [F1] hotkeys
  editor_main.c  Project Hub -> free-fly editor, drag-open .omcv, [Alt] T/CT/A/B, [0] wand, [ESC] menu
tools/           gen_maps_v4.py, gen_voxel_maps.py, import_schem.py, bot.c, smoke_test.*, package.ps1/.sh (+ .github/workflows/release.yml)
```

## Status
v9.1 release ready: animated liquid water + shared fluid/blast physics engine, brighter BSL lighting,
UDP server guide (SERVER_GUIDE.md), and C ABI v1 cross-platform server plugin interface.
