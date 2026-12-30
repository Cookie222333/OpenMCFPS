# OpenMCFPS 独立服务端开服指南 & 插件开发文档

## 1. 网络协议说明：TCP 还是 UDP？

OpenMCFPS 服务端使用 **纯 UDP 协议**（底层基于轻量级游戏网络库 **ENet 1.3.18**）：

- **默认端口**：**`27015 / UDP`**（可通过 `--port` 自定义）
- **传输机制**：在 UDP 之上划分两个逻辑通道——通道 0 发送低延迟不可靠玩家状态快照（30 Hz Tick），通道 1 发送可靠事件（击杀、换枪、买枪、投掷物、C4 下包/拆包、回合切换），避免 TCP 队头阻塞导致的卡顿。
- **带宽与硬件占用**：
  - 程序体积：仅 ~290 KB，无任何显卡/GUI 依赖，可在最低配云服务器（1 核 512 MB 内存）稳定运行。
  - 带宽占用：10 人满编对战约 **10–15 KB/s**（约 0.12 Mbps），极省流量。

> **重要**：在云服务器安全组、路由器端口转发或系统防火墙中，必须放行 **UDP** 协议端口（默认 `27015`），放行 TCP 是连不上的！

---

## 2. 快速开服（Windows / Linux / macOS）

### 前提准备
解压发行包后，确保 `tinyfps_server`（Windows 为 `tinyfps_server.exe`）与 `assets/` 文件夹处于**同一目录**（服务端需要读取 `assets/maps/*.omcv` 和 `*.txt` 进行权威 3D 体素碰撞与防作弊命中校验）。

### Windows 开服
```powershell
# 启动默认 5v5 Dust2 爆破模式（端口 27015/UDP，自动补 6 个机器人）
.\tinyfps_server.exe --port 27015 --map 0 --mode defuse --bots 6 --limit 13

# 放行 Windows 防火墙 UDP 27015（管理员 PowerShell 执行一次即可）
New-NetFirewallRule -DisplayName "OpenMCFPS Server UDP 27015" -Direction Inbound -Protocol UDP -LocalPort 27015 -Action Allow
```

### Linux 开服（推荐用于云服务器 / VPS）
```bash
chmod +x ./tinyfps_server

# 前台测试运行
./tinyfps_server --port 27015 --bind 0.0.0.0 --map 0 --mode defuse --bots 6 --limit 13

# 后台常驻运行（使用 nohup 或 systemd / tmux / screen）
nohup ./tinyfps_server --port 27015 --bind 0.0.0.0 --map 0 --mode defuse --bots 4 > server.log 2>&1 &

# 放行 Linux 防火墙 UDP 27015
# Ubuntu / Debian (ufw):
sudo ufw allow 27015/udp
# CentOS / Rocky / Alma (firewalld):
sudo firewall-cmd --permanent --add-port=27015/udp && sudo firewall-cmd --reload
```

### macOS 开服
```bash
chmod +x ./tinyfps_server
./tinyfps_server --port 27015 --map 0 --mode defuse --bots 6 --limit 13
```

### 玩家如何加入服务器？
1. 若在**同一局域网**：主机把内网 IP（如 `192.168.1.20`）发给朋友。
2. 若在**公网云服务器**：在云厂商控制台「安全组 / 防火墙」新增入站规则：**协议 `UDP`，端口 `27015`，源 `0.0.0.0/0`**。
3. 玩家打开 `OpenMCFPS` 客户端 → 点击 **多人对战 (加入)** → 输入 `服务器IP` 与端口 `27015` → 连接即可！

---

## 3. 命令行参数大全

| 参数 | 默认值 | 说明 |
|---|---|---|
| `--port <端口>` | `27015` | 监听的 UDP 端口号 |
| `--bind <地址>` | `0.0.0.0` | 绑定网卡 IP（默认监听全部网卡） |
| `--map <编号>` | `0` | 地图索引：`0` = Dust2 沙漠之城，`1` = Aim_Botz，`2+` = 自定义地图 |
| `--mode <模式>` | `defuse` | 游戏模式：`defuse`（CS2 经济爆破）/ `ffa`（个人死斗）/ `tdm`（团队死斗） |
| `--bots <数量>` | `0` | 自动填充的 A* 战术机器人数量（`0..9`） |
| `--limit <分数>` | `13` / `20` | 爆破模式为先胜回合数（默认 13，半场换边）；死斗模式为击杀上限 |
| `--timelimit <秒>` | `300` | 死斗模式单局时间限制（秒） |
| `--plugins <目录>` | `plugins` | 动态插件加载目录（自动扫描 `.dll` / `.so` / `.dylib`） |
| `--ticks <数>` | `0` | 运行指定 tick 数后自动退出（`0` = 永久运行，常用于自动化测试） |
| `--help` / `-h` | — | 打印帮助信息 |

---

## 4. 部署自定义地图到服务端

1. 使用 `tinyfps_editor` 制作并导出地图后，将 `<地图名>.omcv` 与 `<地图名>.txt` 复制到服务端的 `assets/maps/` 目录。
2. 在服务端的 `assets/maps/custom_maps.txt` 中追加一行地图文件名（不含后缀，例如 `my_arena`），然后用 `--map 2` 启动即可。
3. 客户端玩家也需在「创建房间」里导入同一份地图文件，确保双方地图一致。

---

## 5. 服务端插件系统（C ABI v1 预留接口）

OpenMCFPS 服务端内置轻量级动态插件加载器，支持在不重新编译服务端的前提下通过 **C / C++ / Rust / Zig** 编写插件（导出 C ABI 动态库：Windows `.dll`、Linux `.so`、macOS `.dylib`）。

### 加载方式
将编译好的插件放入服务端同级目录的 `plugins/` 文件夹（或用 `--plugins <目录>` 指定），启动时服务端会自动扫描并加载所有有效插件；若 `plugins/` 目录不存在则零开销跳过。客户端内置「创建房间」同样支持从同目录 `plugins/` 加载插件。

### 插件 SDK 头文件
见 [`server/plugin_api.h`](server/plugin_api.h)（独立零依赖，编译插件只需 `#include "plugin_api.h"`）。

#### 服务端提供给插件的宿主 API（`OmcHostApi`）
| 接口 | 说明 |
|---|---|
| `log_msg(name, msg)` | 打印带插件前缀的控制台日志 |
| `get_tick()` | 获取当前 30 Hz 权威 Tick 计数 |
| `get_game_mode()` / `get_round_num()` | 获取当前模式（0=爆破, 1=FFA, 2=TDM）与回合数 |
| `get_scores(&t, &ct)` | 获取 T / CT 当前比分 |
| `get_player_count()` | 获取当前在线人数 |
| `get_player_info(id, &view)` | 读取指定玩家完整状态（队别、血量、护甲、金钱、武器、K/D、坐标、名字） |
| `give_money(id, delta)` | 增减玩家金钱（自动限制在 `$0..$16000`） |
| `set_hp(id, hp)` | 设置存活玩家生命值（`1..100`） |
| `give_weapon(id, weapon_id)` | 给玩家发放并立即装备指定武器并补满弹药 |

#### 插件可注册的事件回调（`OmcPluginInfo`，不需要的填 `NULL`）
| 回调 | 触发时机 |
|---|---|
| `on_init(host)` / `on_shutdown()` | 插件加载初始化（返回 `0` 成功）与服务器关闭卸载 |
| `on_tick(tick)` | 每 30 Hz 服务端帧触发一次 |
| `on_player_join(id, name, team, is_bot)` | 玩家进入服务器完成握手时 |
| `on_player_leave(id, name)` | 玩家断开连接时 |
| `on_player_kill(attacker, victim, weapon, hs)` | 发生击杀时（含爆头标记 `hs`） |
| `on_round_start(round_num)` | 新回合开始时 |
| `on_round_end(round_num, winner, t, ct)` | 回合结算时 |
| `on_bomb_event(event_type, player_id, site)` | C4 安放（1）/ 拆除（2）/ 爆炸（3）时 |

### 编译并测试内置示例插件（`plugins/example_plugin.c`）
示例插件演示了「每次爆头击杀额外奖励 `$300` + 打印进房/下包/回合日志」：

```bash
# Windows (MSVC 开发者命令行)
cl /LD /O2 /Iserver plugins/example_plugin.c /Fe:plugins/example_plugin.dll

# Linux (GCC)
gcc -shared -fPIC -O2 -Iserver plugins/example_plugin.c -o plugins/example_plugin.so

# macOS (Clang)
clang -shared -fPIC -O2 -Iserver plugins/example_plugin.c -o plugins/example_plugin.dylib
```

编译后直接运行 `./tinyfps_server --port 27015 --plugins plugins --bots 4`，控制台出现 `[plugin] loaded 'hs_bonus' v1.0.0` 即代表加载成功！
