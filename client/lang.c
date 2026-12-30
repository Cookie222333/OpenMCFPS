#include "lang.h"

#include <stdio.h>
#include "map.h"
#include "protocol.h"
#include "weapons.h"

static LangId cur_lang = LANG_ZH;

static const char *UI_STR[STR_COUNT][2] = {
    { "加入服务器", "Join Server" },
    { "创建房间 (爆破 / 人机)", "Host Match" },
    { "单人练枪靶场", "Practice Range" },
    { "武器图鉴与配装", "Armory & Loadout" },
    { "正版 MC 皮肤与披风", "MC Skin & Cape" },
    { "画面 / 准心 / 设置", "Settings & Crosshair" },
    { "退出游戏", "Quit" },
    { "加入联机对战", "Join Online Server" },
    { "创建爆破 / 竞技房间", "Create Tactical Match" },
    { "系统设置", "Settings" },
    { "对局已暂停", "Match Paused" },
    { "正版 MC 皮肤与披风中心", "Minecraft Skin & Cape" },
    { "武器购买与配装 [B]", "Weapon Buy Menu [B]" },
    { "准心自定义编辑器", "Crosshair Editor" },
    { "正版 MC 用户名", "MC Username" },
    { "服务器 IP / 域名", "Server Address" },
    { "端口", "Port" },
    { "地图", "Map" },
    { "AI 数量", "Bots" },
    { "对战模式", "Game Mode" },
    { "爆破模式 (5v5 经典)", "Bomb Defusal" },
    { "个人死斗 (FFA)", "Free-for-All" },
    { "团队死斗 (TDM)", "Team Deathmatch" },
    { "进攻方 (T)", "Attackers (T)" },
    { "防守方 (CT)", "Defenders (CT)" },
    { "立即连接", "Connect" },
    { "开始对局", "Start Match" },
    { "返回", "Back" },
    { "保存并应用", "Save & Apply" },
    { "拉取正版皮肤", "Fetch Mojang Skin" },
    { "返回战斗", "Resume" },
    { "重新连接", "Reconnect" },
    { "离开对局", "Leave Match" },
    { "鼠标灵敏度", "Mouse Sensitivity" },
    { "开镜灵敏度倍率", "ADS Sensitivity" },
    { "视野范围 FOV", "Field of View" },
    { "主音量", "Master Volume" },
    { "渲染画质", "Graphics Quality" },
    { "显示模式 (F11)", "Display Mode (F11)" },
    { "网络延迟模拟", "Network Sim" },
    { "界面语言: 简体中文", "Language: English" },
    { "红点瞄具准星颜色", "Reflex Sight Color" },
    { "低", "LOW" }, { "中", "MED" }, { "高", "HIGH" },
    { "无边框全屏", "Borderless Full" }, { "窗口模式", "Windowed" },
    { "练枪靶场 (按 B 随时换枪)", "PRACTICE ([B] Weapons)" },
    { "换弹中...", "RELOADING..." },
    { "已阵亡 · 等待本回合结束", "ELIMINATED · WAIT FOR ROUND END" },
    { "准备购买阶段 · 按 [B] 购买武器", "BUY PHASE · PRESS [B] TO BUY" },
    { "[1]主 [2]副 [3]刀 [4]C4 [5/6/7]雷/闪/烟 [Q]快切 [右键]瞄准 [G]丢包 [B]商店", "[1]Pri [2]Sec [3]Knife [4]C4 [5/6/7]Nades [Q]Quick [RMB]ADS [G]Drop [B]Buy" },
    { "按住 [左键] 或 [E] 安放红石 C4", "Hold [LMB] or [E] to Plant C4" },
    { "按住 [E] 拆除红石 C4 (5.0s)", "Hold [E] to Defuse C4 (5.0s)" },
    { "C4 炸弹已安放！", "BOMB HAS BEEN PLANTED!" },
    { "C4 炸弹已拆除！", "BOMB HAS BEEN DEFUSED!" },
    { "C4 炸弹已引爆！", "TARGET DESTROYED!" },
    { "进攻方 (T) 赢得本回合！", "ATTACKERS WIN ROUND!" },
    { "防守方 (CT) 赢得本回合！", "DEFENDERS WIN ROUND!" },
    { "半场攻防互换！", "HALFTIME SIDE SWAP!" },
    { "战绩记分板", "SCOREBOARD" },
    { "玩家", "PLAYER" },
    { "击杀", "K" },
    { "阵亡", "D" },
    { "阵营", "TEAM" },
    { "爆头", "HS" },
    { "已携带 C4 炸弹 · 按 [4] 掏出 / [G] 丢给队友", "CARRYING C4 · [4] EQUIP / [G] DROP" },
    { "可购买阶段 · 按 [B] 购买/更换武器", "BUY ZONE OPEN · PRESS [B]" },
    { "购买阶段已结束 (选择将用于下回合)", "BUY CLOSED (SAVED FOR NEXT ROUND)" },
    { "主武器", "Primary Weapons" },
    { "副武器", "Sidearms" },
    { "爆破模式 $800 起步，按 [B] 在购买区购枪/护甲/投掷物（靶场免费全解锁）", "Defusal starts at $800; press [B] in buy zone (free in Practice)" }
};

static const char *WEAP_NAMES[WEAP_COUNT][2] = {
    { "战术折刀",          "Tactical Knife" },
    { "Glock-18 手枪",     "Glock-18" },      { "USP-S 消音手枪",    "USP-S" },
    { "P2000 手枪",        "P2000" },         { "Dual Berettas 双枪","Dual Berettas" },
    { "P250 手枪",         "P250" },          { "Five-SeveN 手枪",   "Five-SeveN" },
    { "Tec-9 手枪",        "Tec-9" },         { "CZ75-Auto 全自动",  "CZ75-Auto" },
    { "Desert Eagle 沙鹰", "Desert Eagle" },  { "R8 左轮手枪",       "R8 Revolver" },
    { "MAC-10 微冲",       "MAC-10" },        { "MP9 冲锋枪",        "MP9" },
    { "MP7 冲锋枪",        "MP7" },           { "MP5-SD 消音微冲",   "MP5-SD" },
    { "UMP-45 冲锋枪",     "UMP-45" },        { "P90 冲锋枪",        "P90" },
    { "PP-Bizon 野牛",     "PP-Bizon" },      { "Nova 霰弹枪",       "Nova" },
    { "XM1014 连喷",       "XM1014" },        { "MAG-7 霰弹枪",      "MAG-7" },
    { "Sawed-Off 短喷",    "Sawed-Off" },     { "M249 轻机枪",       "M249" },
    { "Negev 内格夫",      "Negev" },         { "Galil AR 步枪",     "Galil AR" },
    { "FAMAS 突击步枪",    "FAMAS" },         { "AK-47 突击步枪",    "AK-47" },
    { "M4A4 突击步枪",     "M4A4" },          { "M4A1-S 消音步枪",   "M4A1-S" },
    { "SG 553 步枪",       "SG 553" },        { "AUG 步枪",          "AUG" },
    { "SSG 08 轻狙(鸟狙)", "SSG 08" },        { "AWP 重型狙击枪",    "AWP" },
    { "G3SG1 连狙",        "G3SG1" },         { "SCAR-20 连狙",      "SCAR-20" },
    { "C4 定时炸弹",       "C4 Explosive" }
};

static const char *MAP_NAMES[2][2] = {
    { "沙漠二号 · Dust2 (精雕爆破)", "Dust2 (Defusal)" },
    { "Aim_Botz 360° 练枪靶场",      "Aim_Botz Practice" }
};

void lang_set(LangId id) { cur_lang = (id == LANG_EN) ? LANG_EN : LANG_ZH; }
LangId lang_get(void)    { return cur_lang; }
const char *L(StrId id)  { return (id >= 0 && id < STR_COUNT) ? UI_STR[id][cur_lang] : ""; }
const char *lang_weapon_name(int id) { return (id >= 0 && id < WEAP_COUNT) ? WEAP_NAMES[id][cur_lang] : ""; }
const char *lang_weapon_desc(int id) {
    static char db[96];
    if (id == WEAP_KNIFE) return cur_lang == LANG_ZH ? "轻35 / 重65 / 背刺110 · [F] 指尖旋刀检视" : "L35/H65/Back110 · [F] Spin";
    if (id == WEAP_C4) return cur_lang == LANG_ZH ? "在 A/B 包点按住左键或 E 安放" : "Plant at A or B";
    const WeaponDef *w = weapon_def(id);
    if (cur_lang == LANG_ZH)
        snprintf(db, sizeof db, "爆头 %d(盔%d) · 胸 %d · 弹匣 %d · 击杀+$%d",
                 w->dmg_head, (int)(w->dmg_head * 0.78f), w->dmg_chest, w->mag_size, w->kill_reward);
    else
        snprintf(db, sizeof db, "HS %d(H%d) · CH %d · Mag %d · +$%d",
                 w->dmg_head, (int)(w->dmg_head * 0.78f), w->dmg_chest, w->mag_size, w->kill_reward);
    return db;
}
const char *lang_map_name(int id)
{
    if (id >= 0 && id < 2) return MAP_NAMES[id][cur_lang];
    static char cm[64];
    snprintf(cm, sizeof cm, "%s%s", cur_lang == LANG_ZH ? "[自定义] " : "[Custom] ", map_code(id));
    return cm;
}
