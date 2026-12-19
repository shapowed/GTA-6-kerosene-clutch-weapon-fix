// Clutch No Gun: a Kerosene addon. While you drive in Kerosene's Manual transmission with the controller clutch on L1,
// the game can't pull out a gun, aim, shoot or open the weapon wheel from the driver's seat, so L1 only works the clutch.
// The trade-off: you can't use your gun from the driver's seat in that mode.
//
// - Only as the driver, only in Manual with Drivetrain > Controller Clutch = L1. Automatic, Controller Clutch Off or R1,
//   passengers and on foot: nothing changes, exactly as without the addon.
// - It follows Kerosene by itself: it reads Kerosene's own drivetrain.ini (trans_mode and ctrl_clutch, saved whenever you switch Manual /
//   Automatic in Kerosene's menu or with Num /), so there's no key to press.
// - It only tells the game "ignore these buttons this frame" (PAD::DISABLE_CONTROL_ACTION), every frame. Nothing is
//   kept: the moment you get out, switch to Automatic or turn it off, every button works again. It never touches your
//   weapons, your inventory or the weapon wheel's own settings.
// - Off: Addons > Clutch No Gun > Block the Gun in Manual (saved), or ClutchNoGun-OFF.bat in the VODKA folder.
#include "kerosene_addon.h"
#include "natives.h"

#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#define ADDON_ID "io.github.cyclo.clutch-no-gun"
#define ADDON_NAME "Clutch No Gun"
#define ADDON_VERSION "1.0.1"
KEROSENE_ADDON_MANIFEST(ADDON_ID, ADDON_NAME, ADDON_VERSION, 3);

namespace {
const KeroseneApiV1* g_api = nullptr;
HMODULE g_self = nullptr;
char g_ini[MAX_PATH] = "";
bool g_on = true;
bool g_manual = false;      // Kerosene's Drivetrain: on, in Manual, controller clutch on L1
int g_clutch = 0;           // ctrl_clutch: 0 off, 1 L1, 2 R1
int g_mode = 1;
bool g_iniFound = false;
FILETIME g_iniTime = {};
double g_sinceRead = 99.0;
bool g_blocking = false;
int g_blockedDrives = 0;

// The weapon side of the controls only (the names Kerosene's restricted.cpp lists for 1.0.2.1, the vehicle ones and
// the wheel). Steering, gas, brake, handbrake, horn, camera and Kerosene's own buttons are never in here.
const char* const kInputs[] = {
    "INPUT_VEH_AIM", "INPUT_VEH_ATTACK", "INPUT_VEH_TOGGLE_HOLSTER",
    "INPUT_VEH_SELECT_NEXT_WEAPON", "INPUT_VEH_SELECT_PREV_WEAPON", "INPUT_VEH_PASSENGER_AIM",
    "INPUT_VEH_PASSENGER_ATTACK",
    "INPUT_AIM", "INPUT_ATTACK", "INPUT_ATTACK2", "INPUT_ACCURATE_AIM", "INPUT_TOGGLE_HOLSTER", "INPUT_RELOAD",
    "INPUT_OPEN_WHEEL_MENU", "INPUT_SELECT_WEAPON", "INPUT_SELECT_ITEM_WHEEL", "INPUT_SELECT_NEXT_WHEEL",
    "INPUT_NEXT_WEAPON", "INPUT_PREV_WEAPON", "INPUT_SELECT_NEXT_WEAPON", "INPUT_SELECT_PREV_WEAPON",
    "INPUT_QUICK_EQUIP_ITEM", "INPUT_WEAPON_SPECIAL", "INPUT_WEAPON_SPECIAL_TWO", "INPUT_DETONATE",
    "INPUT_THROW", "INPUT_THROW_GRENADE",
    "INPUT_SELECT_QUICKSELECT_THROWN", "INPUT_SELECT_QUICKSELECT_SIDEARMS_LEFT", "INPUT_SELECT_QUICKSELECT_SIDEARMS_RIGHT",
    "INPUT_SELECT_QUICKSELECT_PRIMARY_LONGARM", "INPUT_SELECT_QUICKSELECT_SECONDARY_LONGARM",
    "INPUT_SELECT_QUICKSELECT_MELEE_NO_UNARMED", "INPUT_SELECT_QUICKSELECT_UNARMED", "INPUT_SELECT_QUICKSELECT_DUALWIELD",
    "INPUT_SELECT_WEAPON_UNARMED", "INPUT_SELECT_WEAPON_MELEE", "INPUT_SELECT_WEAPON_HANDGUN",
    "INPUT_SELECT_WEAPON_SHOTGUN", "INPUT_SELECT_WEAPON_SMG", "INPUT_SELECT_WEAPON_AUTO_RIFLE",
    "INPUT_SELECT_WEAPON_SNIPER", "INPUT_SELECT_WEAPON_HEAVY", "INPUT_SELECT_WEAPON_SPECIAL",
};
constexpr int kCount = int(sizeof kInputs / sizeof kInputs[0]);
uint32_t g_hash[kCount];

uint32_t joaat(const char* s) {
    uint32_t h = 0;
    for (; *s; ++s) {
        char c = *s;
        if (c >= 'A' && c <= 'Z') c = char(c + 32);
        h += static_cast<uint8_t>(c);
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    h += h << 15;
    return h;
}

void log(const char* fmt, ...) {
    char b[300];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    g_api->log(g_api->context, KEROSENE_LOG_INFO, b);
}
void notify(const char* text) {
    if (KEROSENE_API_HAS(g_api, notify)) g_api->notify(g_api->context, text);
}

// Kerosene's drivetrain.ini: enabled=1, trans_mode=0 (Manual) and ctrl_clutch=1 (L1). Read again only when the file changes.
void readMode() {
    WIN32_FILE_ATTRIBUTE_DATA fa{};
    if (!GetFileAttributesExA(g_ini, GetFileExInfoStandard, &fa)) {
        if (g_iniFound) log("can't read %s any more: treating it as Automatic", g_ini);
        g_iniFound = false;
        g_manual = false;
        return;
    }
    if (g_iniFound && CompareFileTime(&fa.ftLastWriteTime, &g_iniTime) == 0) return;
    FILE* f = fopen(g_ini, "rb");
    if (!f) return;  // Kerosene is writing it: next time
    g_iniTime = fa.ftLastWriteTime;
    g_iniFound = true;
    int enabled = 1, mode = 1, clutch = 0;
    char line[256];
    while (fgets(line, sizeof line, f)) {
        if (!strncmp(line, "enabled=", 8)) enabled = atoi(line + 8);
        else if (!strncmp(line, "trans_mode=", 11)) mode = atoi(line + 11);
        else if (!strncmp(line, "ctrl_clutch=", 12)) clutch = atoi(line + 12);
    }
    fclose(f);
    g_mode = enabled ? mode : 1;
    g_clutch = clutch;
    g_manual = enabled != 0 && mode == 0 && clutch == 1;
    log("Kerosene Drivetrain: %s, %s, controller clutch %s", enabled ? "on" : "off", mode == 0 ? "Manual" : "Automatic",
        clutch == 1 ? "L1" : clutch == 2 ? "R1" : "off");
}

bool driving() {
    const Ped me = PLAYER::PLAYER_PED_ID();
    if (!me.valid() || !ENTITY::DOES_ENTITY_EXIST(me) || !PED::IS_PED_IN_ANY_VEHICLE(me, FALSE, FALSE, FALSE)) return false;
    const Vehicle v = PED::GET_VEHICLE_PED_IS_USING(me, FALSE);
    return v.valid() && ENTITY::DOES_ENTITY_EXIST(v) && VEHICLE::GET_PED_IN_VEHICLE_SEAT(v, -1) == me;
}

void KEROSENE_CALL onTick(void*, double dt) {
    g_sinceRead += dt;
    if (g_sinceRead >= 0.5) {  // twice a second is plenty: you switch modes in a menu
        g_sinceRead = 0;
        readMode();
    }
    const bool block = g_on && g_manual && driving();
    if (block != g_blocking) {
        g_blocking = block;
        if (block) ++g_blockedDrives;
        log(block ? "blocking the gun (driving in Manual)" : "gun free again");
    }
    if (!block) return;
    for (int i = 0; i < kCount; ++i) PAD::DISABLE_CONTROL_ACTION(0, g_hash[i], TRUE);
}

void KEROSENE_CALL onToggle(void*, int32_t v) {
    g_on = v != 0;
    notify(g_on ? "Clutch No Gun: on (no gun while driving in Manual)" : "Clutch No Gun: off");
}
void KEROSENE_CALL statusText(void*, char* buf, uint32_t cap) {
    if (!g_on) snprintf(buf, cap, "Off");
    else if (!g_iniFound) snprintf(buf, cap, "Can't find Kerosene's drivetrain.ini");
    else if (g_mode != 0) snprintf(buf, cap, "Waiting: Kerosene is in Automatic");
    else if (!g_manual) snprintf(buf, cap, "Waiting: Controller Clutch isn't L1");
    else if (g_blocking) snprintf(buf, cap, "Blocking the gun now");
    else snprintf(buf, cap, "Ready: blocks the gun when you drive");
}
}  // namespace

extern "C" KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) {
    memset(out, 0, sizeof *out);
    out->size = sizeof *out;
    out->abi_major = KEROSENE_ADDON_ABI_MAJOR;
    out->abi_minor = 3;
    snprintf(out->id, sizeof out->id, "%s", ADDON_ID);
    snprintf(out->name, sizeof out->name, "%s", ADDON_NAME);
    snprintf(out->version, sizeof out->version, "%s", ADDON_VERSION);
    return KEROSENE_OK;
}

extern "C" KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1* api) {
    g_api = api;
    void* c = api->context;
    for (int i = 0; i < kCount; ++i) g_hash[i] = joaat(kInputs[i]);
    // Kerosene's folder: the addon data folder is Kerosene\addons\<id>, else next to this .asi is mods\ beside Kerosene\.
    char dir[MAX_PATH] = "";
    if (KEROSENE_API_HAS(api, get_data_dir) && api->get_data_dir(c, dir, sizeof dir) == KEROSENE_OK && dir[0])
        snprintf(g_ini, sizeof g_ini, "%s\\..\\..\\drivetrain.ini", dir);
    else {
        GetModuleFileNameA(g_self, dir, sizeof dir);
        char* slash = strrchr(dir, '\\');
        if (slash) *slash = 0;
        snprintf(g_ini, sizeof g_ini, "%s\\Kerosene\\drivetrain.ini", dir);
    }
    readMode();

    const KeroMenu m = api->menu_create(c, "Clutch No Gun");
    KeroItem t = api->add_toggle(c, m, "Block the Gun in Manual",
                                 "On: while you drive in Kerosene's Manual with the clutch on L1, the game can't pull out a gun, aim or open the "
                                 "weapon wheel, so L1 is only the clutch. Automatic, clutch Off or R1, passengers and on foot are untouched.",
                                 g_on ? 1 : 0, onToggle, nullptr);
    if (t && KEROSENE_API_HAS(api, item_set_saved)) api->item_set_saved(c, t, 1);
    api->add_info(c, m, "Status", "What Clutch No Gun is doing right now.", statusText, nullptr);
    api->register_tick(c, onTick, nullptr);
    log("Clutch No Gun %s ready: %d weapon controls, mode from %s", ADDON_VERSION, kCount, g_ini);
    return KEROSENE_OK;
}

extern "C" KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown(void) {}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) { g_self = inst; DisableThreadLibraryCalls(inst); }
    return TRUE;
}
