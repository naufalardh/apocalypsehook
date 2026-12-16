#include "main.h"
#include "natives.h"

#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#ifndef VK_GAMEPAD_A
#define VK_GAMEPAD_A          0xC3
#define VK_GAMEPAD_B          0xC4
#define VK_GAMEPAD_DPAD_UP    0xCB
#define VK_GAMEPAD_DPAD_DOWN  0xCC
#define VK_GAMEPAD_DPAD_LEFT  0xCD
#define VK_GAMEPAD_DPAD_RIGHT 0xCE
#endif

namespace {

constexpr float kPi = 3.14159265358979323846f;

// Verified GTA VI 1.0.2.1 aircraft model keys (from ViceHook spawnlist.h).
constexpr uint64_t kPlaneModels[] = {
    0x719E595BD68E4625ull, // jet (airliner)
    0xC4B9356855245200ull, // jet2 (airliner)
    0xA12D0ADFB58E0BC1ull, // shamal (private jet)
    0x67A1CBFE0ADDFD54ull, // mammatus (prop plane)
    0xAFBE251620DAF34Dull, // dodo (seaplane)
    0x964E35F77D2E6F77ull, // buzzard (attack heli)
    0x7261F9EAA39B720Eull, // maverick (heli)
};
constexpr int kPlaneModelCount = static_cast<int>(sizeof(kPlaneModels) / sizeof(kPlaneModels[0]));

// Verified GTA VI 1.0.2.1 wreck car models (civilian + police cruiser).
constexpr uint64_t kWreckModels[] = {
    0xC90B5928E300DA7Full, // cruiser (police)
    0x01A1AE9AB2380F78ull, // dominator
    0x4A107770FE63D53Aull, // buffalo
    0xC9B18CF6B7CCF553ull, // dominator7
    0x006FB8715D528CAEull, // buffalo6
};
constexpr int kWreckModelCount = static_cast<int>(sizeof(kWreckModels) / sizeof(kWreckModels[0]));

// Verified GTA VI 1.0.2.1 meteor / rubble prop keys.
constexpr uint64_t kMeteorModels[] = {
    0xE6FA369264867AA8ull, // prop_am_collect_meteorite_alien_01a
    0x6B290A83BBAEAE7Full, // prop_am_rub_rubble_01a
    0x60CAF19C7F48CEE0ull, // prop_am_rub_rubble_02a
    0x47F679F6601BA193ull, // prop_am_rub_rubble_03a
    0x602C02C7D5EFC230ull, // prop_am_rub_rubble_04a
    0x1021A97658C3C0C3ull, // prop_am_rub_rubble_05a
};
constexpr int kMeteorModelCount = static_cast<int>(sizeof(kMeteorModels) / sizeof(kMeteorModels[0]));

// Verified GTA VI 1.0.2.1 tumbling street debris props.
constexpr uint64_t kDebrisModels[] = {
    0x656BFB2EE8231A98ull, // prop_am_barrel_gang_kolt_01a
    0xC72154012F062CC2ull, // prop_am_barrel_gang_kolt_02a
    0x562D22A2B2A59D6Aull, // prop_am_dumpster_01a
    0x6B290A83BBAEAE7Full, // prop_am_rub_rubble_01a
    0x47F679F6601BA193ull, // prop_am_rub_rubble_03a
};
constexpr int kDebrisModelCount = static_cast<int>(sizeof(kDebrisModels) / sizeof(kDebrisModels[0]));

// Verified GTA VI 1.0.2.1 weapon spec keys (from ViceHook weaponlist.h).
constexpr uint32_t kRiotWeapons[] = {
    0x63701876u, // Duke 1922 Pistol
    0x29EB8AE0u, // Fairview Kalinga .50
    0x63900E61u, // Duke Mustang .357 Revolver
    0x3B209582u, // Deever Tech DSG SMG
    0x42A2194Au, // Schlamm DW-9 SMG
    0x9B877501u, // Vom Feuer VF5
    0x2E40179Cu, // Girardi AZ1200 Shotgun
    0xE33BF980u, // Shotgun
};
constexpr int kRiotWeaponCount = static_cast<int>(sizeof(kRiotWeapons) / sizeof(kRiotWeapons[0]));

// Verified GTA VI 1.0.2.1 melee/blade weapon spec keys (from ViceHook weaponlist.h kW11).
constexpr uint32_t kRiotMeleeWeapons[] = {
    0x4969611Cu, // Combat Knife
    0xED6E6008u, // Machete
    0x6B992EEEu, // Hunting Knife
    0x98E79C22u, // Chef's Knife
    0xD5B28DE0u, // Cleaver
    0x8D6185FCu, // Bushcraft Knife
    0x29E48687u, // Baseball Bat
    0xD39BACD9u, // Crowbar
};
constexpr int kRiotMeleeCount = static_cast<int>(sizeof(kRiotMeleeWeapons) / sizeof(kRiotMeleeWeapons[0]));

// Verified GTA VI 1.0.2.1 gang ped models (from ViceHook spawnlist.h kM224).
constexpr uint64_t kGangFactionA[] = {
    0x724ABB11BF7F968Full, // g_m_m_cashcity_00
    0xBD770653856867A6ull, // g_f_m_cashcity_00
    0xE04258F0C2377648ull, // g_f_m_kingfishers_00
    0xE530E201D561E896ull, // g_m_m_cmp_ccart_00
};
constexpr int kGangFactionACount = static_cast<int>(sizeof(kGangFactionA) / sizeof(kGangFactionA[0]));

constexpr uint64_t kGangFactionB[] = {
    0xD507B1E6ED90A635ull, // g_f_m_guardia_00
    0xE0C62E31266A361Aull, // g_f_m_m7mara_00
    0x9739BBF778300C33ull, // g_f_m_polillanegra_00
    0x24EBDE8C8D81E063ull, // g_m_m_cmp_chop_00
    0x0E84B9588F32D6CFull, // g_m_m_cmp_chop_grd_00
    0x339426C6C267F239ull, // g_f_m_san4san_00
};
constexpr int kGangFactionBCount = static_cast<int>(sizeof(kGangFactionB) / sizeof(kGangFactionB[0]));

enum class SkyMode : int {
    Thunder     = 0,
    Hurricane   = 1,
    Smog        = 2,
    SmoothCycle = 3,
};

enum class Intensity : int {
    Low     = 0,
    Medium  = 1,
    High    = 2,
    Extreme = 3,
};

struct Config {
    bool      enabled          = false;
    bool      fallingPlanes    = true;
    bool      meteorShower     = true;
    bool      trafficRiot      = true;
    bool      worldFires       = true; // Road, tree & building fires (Molotov/petrol blasts)
    bool      burningWrecks    = true; // Flaming wrecked cars scattered on roads
    bool      alarmsAndSirens  = true; // Wailing car alarms & driverless sirens
    bool      hurricaneDebris  = true; // Hurricane wind + tumbling burning barrels/rubble
    bool      cityChaos        = true; // Ped rioters
    bool      gangWar          = true; // Active sidewalk gang war squads inside Chaos Radius
    bool      infectedHorde    = false; // Unarmed sprinting melee horde instead of guns
    bool      apocalypseSky    = true; // Dark apocalypse sky + lightning
    SkyMode   skyMode          = SkyMode::SmoothCycle; // Smooth Hurricane/Thunder/Smog cycle by default
    bool      duskLock         = false; // Lock dusk/night (20:30) so flames pop
    bool      blackoutMode     = false; // Power outage + midnight darkness
    bool      forwardCone      = false; // Default OFF: full 360° Local Chaos Radius
    bool      earthquakeShake  = true;
    float     chaosRadius      = 85.0f; // Local area radius (40..160 m)
    Intensity intensity        = Intensity::High;
    bool      playerGodMode    = false;
    bool      protectCompanion = true;
    bool      blockMenuInput   = true;
};

struct FallingPlane {
    Vehicle veh{};
    Vector3 targetRoad{};
    float   dirX       = 0.0f; // locked unit forward vector (never spins!)
    float   dirY       = 1.0f;
    float   heading    = 0.0f;
    float   bankDeg    = 0.0f;
    float   cruiseSpd  = 68.0f;
    DWORD   spawnTime  = 0;
    DWORD   diveStart  = 0;
    DWORD   impactTime = 0;
    DWORD   lastTrail  = 0;
    bool    diving     = false;
    bool    exploded   = false;
};

struct FallingMeteor {
    Object  obj{};
    Vector3 vel{};
    DWORD   spawnTime = 0;
    DWORD   lastTrail = 0;
    bool    impacted  = false;
};

struct BurningSpot {
    Vector3 pos{};
    Vector3 normal{};
    DWORD   spawnTime = 0;
    DWORD   lastBurn  = 0;
};

struct RoadWreck {
    Vehicle veh{};
    Vector3 pos{};
    DWORD   spawnTime = 0;
    DWORD   lastBurn  = 0;
};

struct WindDebris {
    Object  obj{};
    DWORD   spawnTime = 0;
    DWORD   lastPush  = 0;
};

struct StreetRioter {
    Ped   ped{};
    int   faction      = 0; // 0 = Faction A (GANG_1), 1 = Faction B (GANG_2)
    DWORD spawnTime    = 0;
    DWORD deadTime     = 0;
    DWORD lastRetarget = 0;
};

HMODULE g_module = nullptr;
wchar_t g_iniPath[MAX_PATH] = {};
Config  g_cfg{};

enum class MenuPage : int {
    Main         = 0,
    Presets      = 1,
    QuickActions = 2,
    Disasters    = 3,
    Riot         = 4,
    Atmosphere   = 5,
    Survival     = 6,
};

bool     g_menuOpen       = false;
MenuPage g_menuPage       = MenuPage::Main;
int      g_selected       = 0;
int      g_mainSelected   = 0;
bool  g_riotApplied     = false;
bool  g_godWasApplied   = false;
bool  g_clockPaused     = false;
bool  g_windApplied     = false;
bool  g_blackoutApplied = false;
bool  g_weatherApplied  = false;
int   g_appliedSkyMode  = -1;
float g_windAngle       = 0.7f;
float g_camForwardAng   = 0.0f;
int   g_skyStage        = 0;
int   g_riotGroupIdx    = 0;

bool  g_reqSpawnPlane   = false;
bool  g_reqSpawnMeteor  = false;
bool  g_reqIgniteArea   = false;
bool  g_reqSpawnWreck   = false;
bool  g_reqSpawnGangWar = false;
bool  g_reqStopAll      = false;

DWORD g_nextPlaneMs     = 0;
DWORD g_nextMeteorMs    = 0;
DWORD g_nextTrafficMs   = 0;
DWORD g_nextFireMs      = 0;
DWORD g_nextWreckMs     = 0;
DWORD g_nextDebrisMs    = 0;
DWORD g_nextChaosMs     = 0;
DWORD g_nextGangMs      = 0;
DWORD g_nextQuakeMs     = 0;
DWORD g_lastWeatherMs   = 0;
DWORD g_lastLightMs     = 0;

std::vector<FallingPlane>  g_planes;
std::vector<FallingMeteor> g_meteors;
std::vector<BurningSpot>   g_burnSpots;
std::vector<RoadWreck>     g_wrecks;
std::vector<WindDebris>    g_debris;
std::vector<StreetRioter>  g_gangRioters;
std::vector<Entity>        g_riotedVehs;
std::vector<Entity>        g_riotedPeds;

enum class UiAction { None, Up, Down, Left, Right, Enter, Back, ToggleMenu, QuickToggle };
UiAction g_pendingAction = UiAction::None;

uint32_t g_rngState = 0x5EED1234u;

uint32_t rngNext() {
    uint32_t x = g_rngState;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g_rngState = x ? x : 0xA5A5A5A5u;
    return g_rngState;
}

float rngFloat(float lo, float hi) {
    float t = static_cast<float>(rngNext() & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
    return lo + (hi - lo) * t;
}

int rngInt(int lo, int hi) {
    if (hi <= lo) return lo;
    return lo + static_cast<int>(rngNext() % static_cast<uint32_t>(hi - lo + 1));
}

uint32_t joaat(const char* s) {
    uint32_t h = 0;
    for (; *s; ++s) {
        unsigned char c = static_cast<unsigned char>(*s);
        if (c >= 'A' && c <= 'Z') c = static_cast<unsigned char>(c + 32);
        h += c;
        h += (h << 10);
        h ^= (h >> 6);
    }
    h += (h << 3);
    h ^= (h >> 11);
    h += (h << 15);
    return h;
}

float dist2D(const Vector3& a, const Vector3& b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

// ---- INI persistence ------------------------------------------------------
void buildIniPath(HMODULE mod) {
    wchar_t path[MAX_PATH] = {};
    if (GetModuleFileNameW(mod, path, MAX_PATH) == 0) return;
    wchar_t* dot = wcsrchr(path, L'.');
    if (dot) *dot = L'\0';
    wcscat_s(path, MAX_PATH, L".ini");
    wcscpy_s(g_iniPath, MAX_PATH, path);
}

int readIniInt(const wchar_t* key, int defVal) {
    return static_cast<int>(GetPrivateProfileIntW(L"apocalypse", key, defVal, g_iniPath));
}

void writeIniInt(const wchar_t* key, int val) {
    wchar_t buf[32] = {};
    swprintf(buf, 32, L"%d", val);
    WritePrivateProfileStringW(L"apocalypse", key, buf, g_iniPath);
}

void loadConfig() {
    if (!g_iniPath[0]) return;
    g_cfg.enabled          = readIniInt(L"auto_start", 0) != 0;
    g_cfg.fallingPlanes    = readIniInt(L"falling_planes", 1) != 0;
    g_cfg.meteorShower     = readIniInt(L"meteor_shower", 1) != 0;
    g_cfg.trafficRiot      = readIniInt(L"traffic_riot", 1) != 0;
    g_cfg.worldFires       = readIniInt(L"world_fires", 1) != 0;
    g_cfg.burningWrecks    = readIniInt(L"burning_wrecks", 1) != 0;
    g_cfg.alarmsAndSirens  = readIniInt(L"alarms_sirens", 1) != 0;
    g_cfg.hurricaneDebris  = readIniInt(L"hurricane_debris", 1) != 0;
    g_cfg.cityChaos        = readIniInt(L"city_chaos", 1) != 0;
    g_cfg.gangWar          = readIniInt(L"gang_war", 1) != 0;
    g_cfg.infectedHorde    = readIniInt(L"infected_horde", 0) != 0;
    g_cfg.apocalypseSky    = readIniInt(L"apocalypse_sky", 1) != 0;
    int sky = readIniInt(L"sky_mode", static_cast<int>(SkyMode::SmoothCycle));
    if (sky < 0 || sky > 3) sky = 0;
    g_cfg.skyMode          = static_cast<SkyMode>(sky);
    g_cfg.duskLock         = readIniInt(L"dusk_lock", 0) != 0;
    g_cfg.blackoutMode     = readIniInt(L"blackout_mode", 0) != 0;
    g_cfg.forwardCone      = readIniInt(L"forward_cone", 0) != 0;
    g_cfg.earthquakeShake  = readIniInt(L"earthquake_shake", 1) != 0;
    int rad = readIniInt(L"chaos_radius", 85);
    g_cfg.chaosRadius      = static_cast<float>(std::clamp(rad, 40, 160));
    int inten = readIniInt(L"intensity", static_cast<int>(Intensity::High));
    if (inten < 0 || inten > 3) inten = 2;
    g_cfg.intensity        = static_cast<Intensity>(inten);
    g_cfg.playerGodMode    = readIniInt(L"player_god_mode", 0) != 0;
    g_cfg.protectCompanion = readIniInt(L"protect_companion", 1) != 0;
    g_cfg.blockMenuInput   = readIniInt(L"block_menu_input", 1) != 0;
}

void saveConfig() {
    if (!g_iniPath[0]) return;
    writeIniInt(L"auto_start", g_cfg.enabled ? 1 : 0);
    writeIniInt(L"falling_planes", g_cfg.fallingPlanes ? 1 : 0);
    writeIniInt(L"meteor_shower", g_cfg.meteorShower ? 1 : 0);
    writeIniInt(L"traffic_riot", g_cfg.trafficRiot ? 1 : 0);
    writeIniInt(L"world_fires", g_cfg.worldFires ? 1 : 0);
    writeIniInt(L"burning_wrecks", g_cfg.burningWrecks ? 1 : 0);
    writeIniInt(L"alarms_sirens", g_cfg.alarmsAndSirens ? 1 : 0);
    writeIniInt(L"hurricane_debris", g_cfg.hurricaneDebris ? 1 : 0);
    writeIniInt(L"city_chaos", g_cfg.cityChaos ? 1 : 0);
    writeIniInt(L"gang_war", g_cfg.gangWar ? 1 : 0);
    writeIniInt(L"infected_horde", g_cfg.infectedHorde ? 1 : 0);
    writeIniInt(L"apocalypse_sky", g_cfg.apocalypseSky ? 1 : 0);
    writeIniInt(L"sky_mode", static_cast<int>(g_cfg.skyMode));
    writeIniInt(L"dusk_lock", g_cfg.duskLock ? 1 : 0);
    writeIniInt(L"blackout_mode", g_cfg.blackoutMode ? 1 : 0);
    writeIniInt(L"forward_cone", g_cfg.forwardCone ? 1 : 0);
    writeIniInt(L"earthquake_shake", g_cfg.earthquakeShake ? 1 : 0);
    writeIniInt(L"chaos_radius", static_cast<int>(g_cfg.chaosRadius));
    writeIniInt(L"intensity", static_cast<int>(g_cfg.intensity));
    writeIniInt(L"player_god_mode", g_cfg.playerGodMode ? 1 : 0);
    writeIniInt(L"protect_companion", g_cfg.protectCompanion ? 1 : 0);
    writeIniInt(L"block_menu_input", g_cfg.blockMenuInput ? 1 : 0);
    showNotification("ApocalypseHook: saved settings to ApocalypseHook.ini");
}

// ---- Timing & caps by intensity (tuned for smooth FPS) --------------------
float intensityMultiplier() {
    switch (g_cfg.intensity) {
        case Intensity::Low:     return 1.85f;
        case Intensity::Medium:  return 1.25f;
        case Intensity::High:    return 0.80f;
        case Intensity::Extreme: return 0.48f;
    }
    return 1.0f;
}

int maxActivePlanes()  {
    switch (g_cfg.intensity) {
        case Intensity::Low:     return 1;
        case Intensity::Medium:  return 2;
        case Intensity::High:    return 3;
        case Intensity::Extreme: return 6;
    }
    return 2;
}
int maxActiveMeteors() { return (g_cfg.intensity == Intensity::Low) ? 2 : (g_cfg.intensity == Intensity::Extreme ? 6 : 4); }
int maxBurnSpots()     { return (g_cfg.intensity == Intensity::Low) ? 6 : (g_cfg.intensity == Intensity::Extreme ? 14 : 10); }
int maxRoadWrecks()    { return (g_cfg.intensity == Intensity::Low) ? 2 : (g_cfg.intensity == Intensity::Extreme ? 5 : 4); }
int maxWindDebris()    { return (g_cfg.intensity == Intensity::Low) ? 2 : (g_cfg.intensity == Intensity::Extreme ? 6 : 4); }
int maxGangRioters()   { return (g_cfg.intensity == Intensity::Low) ? 6 : (g_cfg.intensity == Intensity::Extreme ? 16 : 12); }

// ---- Safe entity & world helpers ------------------------------------------
bool entityExists(Entity e) {
    if (!e.valid()) return false;
    if (nativeExists(0xD1F0E9882BD42914ull)) {
        return ENTITY::DOES_ENTITY_EXIST(e) != FALSE;
    }
    return true;
}

void releaseEntity(Entity e) {
    if (!entityExists(e)) return;
    if (nativeExists(0xE9D4698BB68E2D07ull)) {
        ENTITY::SET_ENTITY_AS_NO_LONGER_NEEDED(reinterpret_cast<Any>(&e));
    }
}

void deleteEntitySafe(Entity e) {
    if (!entityExists(e)) return;
    if (nativeExists(0x42E65B68B32C7387ull)) {
        ENTITY::DELETE_ENTITY(reinterpret_cast<Any>(&e));
    } else {
        releaseEntity(e);
    }
}

void updateCameraForwardAngle(Entity playerPed) {
    if (nativeExists(0xA7D6A859FDAD2D4Aull)) {
        Vector3 camRot = CAM::GET_GAMEPLAY_CAM_ROT(2);
        if (std::isfinite(camRot.z)) {
            // GTA heading 0 = North (+Y), 90 = West (-X) -> math angle = (z + 90) deg
            g_camForwardAng = (camRot.z + 90.0f) * (kPi / 180.0f);
            return;
        }
    }
    if (playerPed.valid() && nativeExists(0xA44F6468DBED263Full)) {
        Vector3 fwd = ENTITY::GET_ENTITY_FORWARD_VECTOR(playerPed);
        if (std::isfinite(fwd.x) && std::isfinite(fwd.y) && (fwd.x != 0.0f || fwd.y != 0.0f)) {
            g_camForwardAng = std::atan2(fwd.y, fwd.x);
        }
    }
}

Vector3 randomOffsetAround(const Vector3& center, float minR, float maxR, float minZ, float maxZ) {
    float angle = rngFloat(0.0f, 2.0f * kPi);
    float radius = rngFloat(minR, maxR);
    Vector3 p{};
    p.x = center.x + std::cos(angle) * radius;
    p.y = center.y + std::sin(angle) * radius;
    p.z = center.z + rngFloat(minZ, maxZ);
    return p;
}

Vector3 randomOffsetBiased(const Vector3& center, float minR, float maxR, float minZ, float maxZ) {
    // When Forward-Cone Spawning is ON, 80% of spawns land inside a +/-65 deg cone ahead of camera.
    float angle = (g_cfg.forwardCone && (rngNext() % 5) != 0)
        ? (g_camForwardAng + rngFloat(-1.15f, 1.15f))
        : rngFloat(0.0f, 2.0f * kPi);
    float radius = rngFloat(minR, maxR);
    Vector3 p{};
    p.x = center.x + std::cos(angle) * radius;
    p.y = center.y + std::sin(angle) * radius;
    p.z = center.z + rngFloat(minZ, maxZ);
    return p;
}

void triggerExplosion(const Vector3& pos, int type, float damageScale, float camShake) {
    if (nativeExists(0x6256DACF8290A709ull)) {
        FIRE::ADD_EXPLOSION(pos, type, damageScale, TRUE, FALSE, camShake);
    }
}

void triggerCamShake(float amp) {
    if (nativeExists(0xAFADFAD6264CE4B9ull)) {
        CAM::SHAKE_GAMEPLAY_CAM(0, amp);
    }
}

bool snapToGround(Vector3& pos) {
    if (!nativeExists(0x9CE61954D5D63565ull)) return false;
    Vector3 probe = pos;
    probe.z += 25.0f;
    alignas(16) float   groundZ[4] = {};
    alignas(16) Vector3 normal{};
    if (MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD(
            probe,
            reinterpret_cast<Any>(groundZ),
            reinterpret_cast<Any>(&normal))) {
        if (std::isfinite(groundZ[0]) && std::fabs(groundZ[0] - pos.z) < 40.0f) {
            pos.z = groundZ[0] + 0.15f;
            return true;
        }
    }
    return false;
}

Vector3 findRandomRoadPointAround(const Vector3& playerPos, float minR, float maxR, float* outHeading = nullptr) {
    Vector3 probe = randomOffsetAround(playerPos, minR, maxR, -2.0f, 2.0f);

    if (nativeExists(0x34DBCCABDC3002B3ull)) {
        alignas(16) Vector3 roadPos{};
        alignas(16) float   roadHeading[4] = {};
        if (PATHFIND::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(
                probe,
                reinterpret_cast<Any>(&roadPos),
                reinterpret_cast<Any>(roadHeading),
                1, 3.0f, FALSE)) {
            float d = dist2D(roadPos, playerPos);
            if (std::isfinite(roadPos.x) && std::isfinite(roadPos.y) && std::isfinite(roadPos.z) &&
                d >= minR * 0.8f && d <= g_cfg.chaosRadius + 25.0f) {
                if (outHeading && std::isfinite(roadHeading[0])) *outHeading = roadHeading[0];
                return roadPos;
            }
        }
    }
    snapToGround(probe);
    if (outHeading) *outHeading = rngFloat(0.0f, 360.0f);
    return probe;
}

Vector3 findNearbyRoadPoint(const Vector3& playerPos, float* outHeading = nullptr) {
    float minR = std::min(18.0f, g_cfg.chaosRadius * 0.30f);
    float maxR = std::max(minR + 10.0f, g_cfg.chaosRadius * 0.90f);
    Vector3 probe = randomOffsetBiased(playerPos, minR, maxR, -2.0f, 2.0f);

    if (nativeExists(0x34DBCCABDC3002B3ull)) {
        alignas(16) Vector3 roadPos{};
        alignas(16) float   roadHeading[4] = {};
        if (PATHFIND::GET_CLOSEST_VEHICLE_NODE_WITH_HEADING(
                probe,
                reinterpret_cast<Any>(&roadPos),
                reinterpret_cast<Any>(roadHeading),
                1, 3.0f, FALSE)) {
            if (std::isfinite(roadPos.x) && std::isfinite(roadPos.y) && std::isfinite(roadPos.z) &&
                dist2D(roadPos, playerPos) <= g_cfg.chaosRadius + 40.0f) {
                if (outHeading && std::isfinite(roadHeading[0])) *outHeading = roadHeading[0];
                return roadPos;
            }
        }
    }
    snapToGround(probe);
    if (outHeading) *outHeading = rngFloat(0.0f, 360.0f);
    return probe;
}

void spawnCrashFireRing(const Vector3& center, DWORD now);

// ---- Cinematic 2-Phase Crashing Planes (Fly In -> Engine Fails -> Dive Into Road) ----
void spawnCrashingPlane(const Vector3& playerPos, DWORD now) {
    if (static_cast<int>(g_planes.size()) >= maxActivePlanes()) return;

    Vector3 targetRoad = findNearbyRoadPoint(playerPos);

    float approachAngle = rngFloat(0.0f, 2.0f * kPi);
    float approachDist  = rngFloat(180.0f, 230.0f);
    Vector3 spawnPos{};
    spawnPos.x = targetRoad.x - std::cos(approachAngle) * approachDist;
    spawnPos.y = targetRoad.y - std::sin(approachAngle) * approachDist;
    spawnPos.z = targetRoad.z + rngFloat(75.0f, 105.0f);

    float dx = targetRoad.x - spawnPos.x;
    float dy = targetRoad.y - spawnPos.y;
    float heading = std::atan2(-dx, dy) * (180.0f / kPi);
    if (heading < 0.0f) heading += 360.0f;

    uint64_t model = kPlaneModels[rngInt(0, kPlaneModelCount - 1)];
    Vehicle veh{};
    if (!spawnVehicle(model, spawnPos, heading, &veh) || !entityExists(veh)) return;

    if (nativeExists(0x294E68AB82610485ull)) ENTITY::FREEZE_ENTITY_POSITION(veh, FALSE);
    if (nativeExists(0x09931CBB0403BB8Cull)) ENTITY::SET_ENTITY_DYNAMIC(veh, TRUE);
    if (nativeExists(0x5EF7C058F31248D7ull)) ENTITY::SET_ENTITY_HAS_GRAVITY(veh, TRUE);
    if (nativeExists(0x3465D18749B305EBull)) VEHICLE::SET_VEHICLE_ENGINE_ON(veh, TRUE, TRUE, FALSE);

    bool extreme = (g_cfg.intensity == Intensity::Extreme);
    float cruiseSpd = extreme ? rngFloat(86.0f, 108.0f) : rngFloat(62.0f, 78.0f);
    if (nativeExists(0x0121BBE16337CEB2ull)) {
        Vector3 rot{ -4.0f, 0.0f, heading, 0.0f };
        ENTITY::SET_ENTITY_ROTATION(veh, rot, 2, TRUE);
    }
    if (nativeExists(0x9E8DE85AF6188E56ull)) {
        VEHICLE::SET_VEHICLE_FORWARD_SPEED(veh, cruiseSpd, TRUE);
    }
    if (nativeExists(0x91692E90E3664484ull)) {
        Vector3 vel{ std::cos(approachAngle) * cruiseSpd, std::sin(approachAngle) * cruiseSpd, extreme ? -6.0f : -3.0f, 0.0f };
        ENTITY::SET_ENTITY_VELOCITY(veh, vel);
    }

    FallingPlane fp{};
    fp.veh        = veh;
    fp.targetRoad = targetRoad;
    fp.dirX       = std::cos(approachAngle);
    fp.dirY       = std::sin(approachAngle);
    fp.heading    = heading;
    fp.bankDeg    = (rngNext() & 1) ? (extreme ? 22.0f : 14.0f) : (extreme ? -22.0f : -14.0f); // steady bank, zero spin
    fp.cruiseSpd  = cruiseSpd;
    fp.spawnTime  = now;
    fp.diveStart  = now + static_cast<DWORD>(extreme ? rngInt(950, 1550) : rngInt(1600, 2400));
    fp.lastTrail  = now;
    g_planes.push_back(fp);
}

void updateFallingPlanes(const Vector3& playerPos, DWORD now) {
    for (size_t i = 0; i < g_planes.size(); ) {
        auto& fp = g_planes[i];
        bool remove = false;

        if (!entityExists(fp.veh)) {
            remove = true;
        } else if (fp.exploded) {
            if (now - fp.impactTime >= 7000) {
                deleteEntitySafe(fp.veh);
                remove = true;
            }
        } else if (now - fp.spawnTime > 12000) {
            deleteEntitySafe(fp.veh);
            remove = true;
        } else {
            Vector3 pos = ENTITY::GET_ENTITY_COORDS(fp.veh, TRUE);
            if (dist2D(pos, playerPos) > g_cfg.chaosRadius + 300.0f) {
                deleteEntitySafe(fp.veh);
                remove = true;
            } else {
                float heightAbove = 100.0f;
                if (nativeExists(0x5F709C16F2C4A451ull)) {
                    heightAbove = ENTITY::GET_ENTITY_HEIGHT_ABOVE_GROUND(fp.veh, TRUE);
                }
                bool collided = nativeExists(0x38B06F0020E78AE1ull) &&
                                ENTITY::HAS_ENTITY_COLLIDED_WITH_ANYTHING(fp.veh) != FALSE;

                if (collided || heightAbove < 8.5f || pos.z <= fp.targetRoad.z + 4.0f) {
                    bool extreme = (g_cfg.intensity == Intensity::Extreme);
                    fp.exploded   = true;
                    fp.impactTime = now;
                    triggerExplosion(pos, 5 /* PLANE */, extreme ? 4.2f : 2.8f, extreme ? 2.0f : 1.4f);
                    triggerExplosion(pos, 3 /* MOLOTOV FIRE POOL */, extreme ? 2.8f : 2.0f, 0.5f);
                    if (extreme) {
                        // Extreme mode: secondary chain-reaction fireballs across the crash zone!
                        for (int b = 0; b < 3; ++b) {
                            Vector3 bp = randomOffsetAround(pos, 5.0f, 13.0f, 0.2f, 2.0f);
                            triggerExplosion(bp, (b == 0) ? 5 : 4 /* PLANE / ROCKET */, 2.6f, 1.0f);
                            triggerExplosion(bp, 3 /* MOLOTOV */, 2.0f, 0.3f);
                        }
                    }
                    spawnCrashFireRing(pos, now);
                    if (nativeExists(0x13A896288A231261ull)) {
                        Entity none{};
                        VEHICLE::EXPLODE_VEHICLE(fp.veh, TRUE, FALSE, none);
                    }
                    triggerCamShake(extreme ? 1.6f : 0.9f);
                } else {
                    bool extreme = (g_cfg.intensity == Intensity::Extreme);
                    // Use locked approach direction so the plane NEVER flips or spins mid-air!
                    float remX = fp.targetRoad.x - pos.x;
                    float remY = fp.targetRoad.y - pos.y;
                    float alongDist = remX * fp.dirX + remY * fp.dirY; // positive while approaching road

                    if (!fp.diving && (now >= fp.diveStart || alongDist < 115.0f)) {
                        fp.diving = true;
                        triggerExplosion(pos, extreme ? 5 : 3 /* ENGINE EXPLOSION */, extreme ? 1.3f : 0.5f, extreme ? 0.6f : 0.2f);
                        if (nativeExists(0x74B9AB107423A466ull)) VEHICLE::SET_VEHICLE_ENGINE_HEALTH(fp.veh, -400.0f);
                        if (nativeExists(0x5BB297DD3B238BE7ull)) FIRE::START_ENTITY_FIRE(fp.veh, 1.5f, 0, 0);
                    }

                    if (!fp.diving) {
                        // PHASE 1: Straight, level flight toward the road (zero spin).
                        if (nativeExists(0x0121BBE16337CEB2ull)) {
                            Vector3 rot{ -2.0f, 0.0f, fp.heading, 0.0f };
                            ENTITY::SET_ENTITY_ROTATION(fp.veh, rot, 2, TRUE);
                        }
                        if (nativeExists(0x91692E90E3664484ull)) {
                            Vector3 vel{ fp.dirX * fp.cruiseSpd, fp.dirY * fp.cruiseSpd, extreme ? -6.0f : -3.5f, 0.0f };
                            ENTITY::SET_ENTITY_VELOCITY(fp.veh, vel);
                        }
                    } else {
                        // PHASE 2: Clean straight burning nosedive onto the road (steady fixed bank, zero spin).
                        float horizSpd = fp.cruiseSpd * (extreme ? 1.02f : 0.92f);
                        float dz = fp.targetRoad.z - pos.z;
                        float tToRoad = std::max(0.5f, std::max(25.0f, alongDist) / horizSpd);
                        float downSpd = extreme
                            ? std::clamp(dz / tToRoad, -58.0f, -34.0f)
                            : std::clamp(dz / tToRoad, -42.0f, -24.0f);

                        float pitchDeg = std::clamp(
                            std::atan2(downSpd, horizSpd) * (180.0f / kPi),
                            extreme ? -48.0f : -40.0f, -18.0f);

                        if (nativeExists(0x0121BBE16337CEB2ull)) {
                            Vector3 rot{ pitchDeg, fp.bankDeg, fp.heading, 0.0f };
                            ENTITY::SET_ENTITY_ROTATION(fp.veh, rot, 2, TRUE);
                        }
                        if (nativeExists(0x91692E90E3664484ull)) {
                            Vector3 vel{ fp.dirX * horizSpd, fp.dirY * horizSpd, downSpd, 0.0f };
                            ENTITY::SET_ENTITY_VELOCITY(fp.veh, vel);
                        }
                        if (now - fp.lastTrail >= (extreme ? 320u : 420u)) {
                            fp.lastTrail = now;
                            if (nativeExists(0x5BB297DD3B238BE7ull)) FIRE::START_ENTITY_FIRE(fp.veh, 1.5f, 0, 0);
                            if (extreme) {
                                // Mid-air fireball trail in Extreme mode!
                                triggerExplosion(pos, 3 /* MOLOTOV PUFF */, 0.8f, 0.15f);
                            }
                        }
                    }
                }
            }
        }

        if (remove) g_planes.erase(g_planes.begin() + static_cast<ptrdiff_t>(i));
        else ++i;
    }
}

// ---- Falling Meteors / Comets (Local Area Only) ---------------------------
void spawnFallingMeteor(const Vector3& playerPos, DWORD now) {
    if (static_cast<int>(g_meteors.size()) >= maxActiveMeteors()) return;

    uint64_t model = kMeteorModels[rngInt(0, kMeteorModelCount - 1)];
    float minR = std::min(18.0f, g_cfg.chaosRadius * 0.25f);
    Vector3 spawnPos = randomOffsetBiased(playerPos, minR, g_cfg.chaosRadius, 115.0f, 185.0f);

    Object obj{};
    if (!spawnObject(model, spawnPos, &obj) || !entityExists(obj)) return;

    if (nativeExists(0x294E68AB82610485ull)) ENTITY::FREEZE_ENTITY_POSITION(obj, FALSE);
    if (nativeExists(0x09931CBB0403BB8Cull)) ENTITY::SET_ENTITY_DYNAMIC(obj, TRUE);
    if (nativeExists(0x5EF7C058F31248D7ull)) ENTITY::SET_ENTITY_HAS_GRAVITY(obj, TRUE);
    if (nativeExists(0x5BB297DD3B238BE7ull)) FIRE::START_ENTITY_FIRE(obj, 1.5f, 0, 0);

    float angle = rngFloat(0.0f, 2.0f * kPi);
    float horiz = rngFloat(18.0f, 42.0f);
    Vector3 vel{ std::cos(angle) * horiz, std::sin(angle) * horiz, rngFloat(-82.0f, -55.0f), 0.0f };
    if (nativeExists(0x91692E90E3664484ull)) ENTITY::SET_ENTITY_VELOCITY(obj, vel);

    FallingMeteor fm{};
    fm.obj       = obj;
    fm.vel       = vel;
    fm.spawnTime = now;
    fm.lastTrail = now;
    g_meteors.push_back(fm);
}

void updateFallingMeteors(DWORD now) {
    for (size_t i = 0; i < g_meteors.size(); ) {
        auto& fm = g_meteors[i];
        bool remove = false;

        if (!entityExists(fm.obj) || now - fm.spawnTime > 10000) {
            deleteEntitySafe(fm.obj);
            remove = true;
        } else {
            Vector3 pos = ENTITY::GET_ENTITY_COORDS(fm.obj, TRUE);
            float heightAbove = 100.0f;
            if (nativeExists(0x5F709C16F2C4A451ull)) {
                heightAbove = ENTITY::GET_ENTITY_HEIGHT_ABOVE_GROUND(fm.obj, TRUE);
            }
            bool collided = nativeExists(0x38B06F0020E78AE1ull) &&
                            ENTITY::HAS_ENTITY_COLLIDED_WITH_ANYTHING(fm.obj) != FALSE;

            if (!fm.impacted && (collided || heightAbove < 5.0f)) {
                fm.impacted = true;
                triggerExplosion(pos, 7 /* LARGE */, 3.0f, 1.4f);
                triggerExplosion(pos, 3 /* MOLOTOV FIRE */, 2.0f, 0.4f);
                spawnCrashFireRing(pos, now);
                if (nativeExists(0xAEF05F7FC9624A4Dull) && (rngNext() & 1)) {
                    MISC::FORCE_LIGHTNING_FLASH();
                }
                triggerCamShake(1.0f);
                deleteEntitySafe(fm.obj);
                remove = true;
            } else if (!fm.impacted) {
                if (nativeExists(0x91692E90E3664484ull)) ENTITY::SET_ENTITY_VELOCITY(fm.obj, fm.vel);
                if (now - fm.lastTrail >= 240) {
                    fm.lastTrail = now;
                    triggerExplosion(pos, 3 /* FIRE TRAIL */, 0.15f, 0.0f);
                }
            }
        }

        if (remove) g_meteors.erase(g_meteors.begin() + static_cast<ptrdiff_t>(i));
        else ++i;
    }
}

// ---- REAL Visible Fires (Roads, Trees & Buildings via Molotov/Petrol Blasts) ----
void igniteSpotVisible(const Vector3& pos, const Vector3& normal) {
    Vector3 p = pos;
    p.x += normal.x * 0.35f;
    p.y += normal.y * 0.35f;
    p.z += normal.z * 0.35f;

    // Molotov (type 3) reliably spawns roaring flames + black smoke in GTA VI!
    triggerExplosion(p, 3 /* MOLOTOV */, 0.85f, 0.12f);

    // Secondary spread point beside it so the blaze looks wide & organic.
    Vector3 p2 = p;
    p2.x += rngFloat(-2.2f, 2.2f);
    p2.y += rngFloat(-2.2f, 2.2f);
    triggerExplosion(p2, 3 /* MOLOTOV */, 0.70f, 0.0f);
}

void spawnCrashFireRing(const Vector3& center, DWORD now) {
    Vector3 base = center;
    snapToGround(base);
    Vector3 up{ 0.0f, 0.0f, 1.0f, 0.0f };
    for (int k = 0; k < 3; ++k) {
        float ang = (2.0f * kPi / 3.0f) * static_cast<float>(k) + rngFloat(-0.3f, 0.3f);
        float rad = rngFloat(3.0f, 6.0f);
        Vector3 pt = base;
        pt.x += std::cos(ang) * rad;
        pt.y += std::sin(ang) * rad;
        snapToGround(pt);
        triggerExplosion(pt, 3 /* MOLOTOV */, 0.9f, 0.0f);

        if (static_cast<int>(g_burnSpots.size()) >= maxBurnSpots()) {
            g_burnSpots.erase(g_burnSpots.begin());
        }
        BurningSpot bs{};
        bs.pos       = pt;
        bs.normal    = up;
        bs.spawnTime = now;
        bs.lastBurn  = now;
        g_burnSpots.push_back(bs);
    }
}

void igniteWorldFire(Entity playerPed, const Vector3& playerPos, DWORD now) {
    // 50% road/ground fire, 50% raycast onto nearby trees, props & building walls/roofs!
    Vector3 hitPos{};
    Vector3 hitNorm{ 0.0f, 0.0f, 1.0f, 0.0f };
    bool found = false;

    bool tryStructureOrTree = (rngNext() & 1) != 0;
    if (tryStructureOrTree &&
        nativeExists(0x5CE1AA79C886F927ull) &&
        nativeExists(0xAEF704E212175383ull)) {
        for (int attempt = 0; attempt < 5; ++attempt) {
            float angle  = rngFloat(0.0f, 2.0f * kPi);
            float height = rngFloat(2.0f, 26.0f); // low hits trees/storefronts, high hits buildings!
            float maxD   = std::max(30.0f, g_cfg.chaosRadius);

            Vector3 from = playerPos;
            from.z += height;
            Vector3 to{
                from.x + std::cos(angle) * maxD,
                from.y + std::sin(angle) * maxD,
                from.z + rngFloat(-4.0f, 8.0f),
                0.0f
            };

            // flags = 1 (world buildings) | 16 (objects/trees/props)
            int handle = SHAPETEST::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE(
                from, to, 1 | 16, playerPed, 0);
            if (handle == 0) continue;

            alignas(16) uint64_t hit[2] = {};
            alignas(16) Vector3  endCoords{};
            alignas(16) Vector3  surfNormal{};
            alignas(16) Entity   hitEnt{};

            SHAPETEST::GET_SHAPE_TEST_RESULT(
                handle,
                reinterpret_cast<Any>(hit),
                reinterpret_cast<Any>(&endCoords),
                reinterpret_cast<Any>(&surfNormal),
                reinterpret_cast<Any>(&hitEnt),
                FALSE);

            if ((hit[0] & 0xFFFFFFFFull) == 0) continue;
            if (!std::isfinite(endCoords.x) || !std::isfinite(endCoords.y) || !std::isfinite(endCoords.z)) continue;
            if (dist2D(endCoords, playerPos) < 12.0f || dist2D(endCoords, playerPos) > g_cfg.chaosRadius + 15.0f) continue;

            if (!std::isfinite(surfNormal.x) || !std::isfinite(surfNormal.y) || !std::isfinite(surfNormal.z)) {
                surfNormal = { -std::cos(angle), -std::sin(angle), 0.2f, 0.0f };
            }
            hitPos  = endCoords;
            hitNorm = surfNormal;
            found   = true;
            break;
        }
    }

    if (!found) {
        // Snap fire right onto a nearby road or sidewalk!
        hitPos = findNearbyRoadPoint(playerPos);
        snapToGround(hitPos);
        if (dist2D(hitPos, playerPos) < 12.0f) {
            hitPos = randomOffsetAround(playerPos, 16.0f, g_cfg.chaosRadius * 0.85f, 0.0f, 0.0f);
            snapToGround(hitPos);
        }
        hitNorm = { 0.0f, 0.0f, 1.0f, 0.0f };
    }

    igniteSpotVisible(hitPos, hitNorm);

    if (static_cast<int>(g_burnSpots.size()) >= maxBurnSpots()) {
        g_burnSpots.erase(g_burnSpots.begin());
    }
    BurningSpot bs{};
    bs.pos       = hitPos;
    bs.normal    = hitNorm;
    bs.spawnTime = now;
    bs.lastBurn  = now;
    g_burnSpots.push_back(bs);
}

void updateWorldFires(const Vector3& playerPos, DWORD now) {
    for (size_t i = 0; i < g_burnSpots.size(); ) {
        auto& bs = g_burnSpots[i];
        if (now - bs.spawnTime > 32000 || dist2D(bs.pos, playerPos) > g_cfg.chaosRadius + 35.0f) {
            g_burnSpots.erase(g_burnSpots.begin() + static_cast<ptrdiff_t>(i));
            continue;
        }
        if (now - bs.lastBurn >= 5500) {
            bs.lastBurn = now;
            igniteSpotVisible(bs.pos, bs.normal);
        }
        ++i;
    }
}

// ---- Burning Road Wrecks + Wailing Alarms & Sirens ------------------------
void applyAlarmOrSiren(Entity veh, bool isPolice) {
    if (!g_cfg.alarmsAndSirens || !entityExists(veh)) return;
    if (isPolice) {
        if (nativeExists(0x4691430DE010F97Cull)) AUDIO::SET_SIREN_WITH_NO_DRIVER(veh, TRUE);
        if (nativeExists(0x313396396BBC68B5ull)) VEHICLE::SET_VEHICLE_ACT_AS_IF_HAS_SIREN_ON(veh, TRUE);
    } else {
        if (nativeExists(0xAF1B44ADE11A2AB3ull)) VEHICLE::SET_VEHICLE_ALARM(veh, TRUE);
    }
}

void spawnBurningWreck(const Vector3& playerPos, DWORD now) {
    if (static_cast<int>(g_wrecks.size()) >= maxRoadWrecks()) return;

    float roadHeading = 0.0f;
    Vector3 roadPos = findNearbyRoadPoint(playerPos, &roadHeading);
    if (dist2D(roadPos, playerPos) < 18.0f) return; // don't spawn on top of player

    // Avoid stacking two wrecks on the exact same spot.
    for (const auto& w : g_wrecks) {
        if (dist2D(w.pos, roadPos) < 12.0f) return;
    }

    int idx = rngInt(0, kWreckModelCount - 1);
    bool isPolice = (idx == 0);
    float wreckHeading = roadHeading + rngFloat(-55.0f, 55.0f);

    Vehicle veh{};
    if (!spawnVehicle(kWreckModels[idx], roadPos, wreckHeading, &veh) || !entityExists(veh)) return;

    if (nativeExists(0x294E68AB82610485ull)) ENTITY::FREEZE_ENTITY_POSITION(veh, FALSE);
    if (nativeExists(0x09931CBB0403BB8Cull)) ENTITY::SET_ENTITY_DYNAMIC(veh, TRUE);

    // Explode & ignite it so it's a real smoking, flaming apocalypse barricade!
    if (nativeExists(0x13A896288A231261ull)) {
        Entity none{};
        VEHICLE::EXPLODE_VEHICLE(veh, TRUE, FALSE, none);
    }
    triggerExplosion(roadPos, 3 /* MOLOTOV */, 0.8f, 0.1f);
    if (nativeExists(0x5BB297DD3B238BE7ull)) FIRE::START_ENTITY_FIRE(veh, 1.5f, 0, 0);
    applyAlarmOrSiren(veh, isPolice);

    RoadWreck rw{};
    rw.veh       = veh;
    rw.pos       = roadPos;
    rw.spawnTime = now;
    rw.lastBurn  = now;
    g_wrecks.push_back(rw);
}

void updateBurningWrecks(const Vector3& playerPos, DWORD now) {
    for (size_t i = 0; i < g_wrecks.size(); ) {
        auto& rw = g_wrecks[i];
        if (!entityExists(rw.veh) ||
            now - rw.spawnTime > 45000 ||
            dist2D(rw.pos, playerPos) > g_cfg.chaosRadius + 55.0f) {
            deleteEntitySafe(rw.veh);
            g_wrecks.erase(g_wrecks.begin() + static_cast<ptrdiff_t>(i));
            continue;
        }
        if (now - rw.lastBurn >= 8000) {
            rw.lastBurn = now;
            if (nativeExists(0x5BB297DD3B238BE7ull)) FIRE::START_ENTITY_FIRE(rw.veh, 1.5f, 0, 0);
        }
        ++i;
    }
}

// ---- Hurricane Wind & Tumbling Burning Debris -----------------------------
void spawnWindDebris(const Vector3& playerPos, DWORD now) {
    if (static_cast<int>(g_debris.size()) >= maxWindDebris()) return;

    Vector3 pos = randomOffsetAround(playerPos, 16.0f, g_cfg.chaosRadius * 0.75f, 2.0f, 8.0f);
    uint64_t model = kDebrisModels[rngInt(0, kDebrisModelCount - 1)];

    Object obj{};
    if (!spawnObject(model, pos, &obj) || !entityExists(obj)) return;

    if (nativeExists(0x294E68AB82610485ull)) ENTITY::FREEZE_ENTITY_POSITION(obj, FALSE);
    if (nativeExists(0x09931CBB0403BB8Cull)) ENTITY::SET_ENTITY_DYNAMIC(obj, TRUE);
    if (nativeExists(0x5EF7C058F31248D7ull)) ENTITY::SET_ENTITY_HAS_GRAVITY(obj, TRUE);
    if (nativeExists(0x5BB297DD3B238BE7ull)) FIRE::START_ENTITY_FIRE(obj, 1.5f, 0, 0);

    float spd = rngFloat(14.0f, 26.0f);
    Vector3 vel{ std::cos(g_windAngle) * spd, std::sin(g_windAngle) * spd, rngFloat(2.0f, 7.0f), 0.0f };
    if (nativeExists(0x91692E90E3664484ull)) ENTITY::SET_ENTITY_VELOCITY(obj, vel);

    WindDebris wd{};
    wd.obj       = obj;
    wd.spawnTime = now;
    wd.lastPush  = now;
    g_debris.push_back(wd);
}

void updateWindDebris(const Vector3& playerPos, DWORD now) {
    for (size_t i = 0; i < g_debris.size(); ) {
        auto& wd = g_debris[i];
        if (!entityExists(wd.obj) || now - wd.spawnTime > 16000) {
            deleteEntitySafe(wd.obj);
            g_debris.erase(g_debris.begin() + static_cast<ptrdiff_t>(i));
            continue;
        }
        Vector3 pos = ENTITY::GET_ENTITY_COORDS(wd.obj, TRUE);
        if (dist2D(pos, playerPos) > g_cfg.chaosRadius + 50.0f) {
            deleteEntitySafe(wd.obj);
            g_debris.erase(g_debris.begin() + static_cast<ptrdiff_t>(i));
            continue;
        }
        if (now - wd.lastPush >= 1200) {
            wd.lastPush = now;
            float spd = rngFloat(10.0f, 20.0f);
            Vector3 vel{ std::cos(g_windAngle) * spd, std::sin(g_windAngle) * spd, rngFloat(1.5f, 4.5f), 0.0f };
            if (nativeExists(0x91692E90E3664484ull)) ENTITY::SET_ENTITY_VELOCITY(wd.obj, vel);
        }
        ++i;
    }
}

// ---- Traffic Riot & Pedestrian Chaos / Infected Horde (Local Area Only) ---
void applyRiotRelationships(bool enable) {
    if (enable == g_riotApplied) return;
    if (!nativeExists(0xC8A5C85240DA1476ull)) return;

    const int rel = enable ? 5 /* Hate */ : 3 /* Neutral */;
    const uint32_t playerGrp = joaat("PLAYER");
    const uint32_t groups[] = {
        joaat("CIVMALE"),
        joaat("CIVFEMALE"),
        joaat("COP"),
        joaat("SECURITY_GUARD"),
        joaat("GANG_1"),
        joaat("GANG_2"),
        joaat("GANG_9"),
        joaat("AMBIENT_GANG_BALLAS"),
        joaat("AMBIENT_GANG_FAMILY"),
    };
    const int n = static_cast<int>(sizeof(groups) / sizeof(groups[0]));
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            if (i == j) {
                // Keep GANG_1 vs GANG_1 friendly so each gang fights rivals; civilians/cops free-for-all.
                if (enable && i <= 1) {
                    PED::SET_RELATIONSHIP_BETWEEN_GROUPS(5 /* Hate */, groups[i], groups[j]);
                } else {
                    PED::SET_RELATIONSHIP_BETWEEN_GROUPS(1 /* Respect */, groups[i], groups[j]);
                }
                continue;
            }
            PED::SET_RELATIONSHIP_BETWEEN_GROUPS(rel, groups[i], groups[j]);
        }
        // Make half the hostile factions (GANG_2 / BALLAS / GANG_9) hate PLAYER too, while everyone hates each other,
        // so NPCs mainly shoot & stab each other while still attacking you if you're in the fight!
        int playerRel = enable ? ((i % 2 == 1) ? 5 /* Hate */ : 3 /* Neutral */) : 3 /* Neutral */;
        PED::SET_RELATIONSHIP_BETWEEN_GROUPS(playerRel, groups[i], playerGrp);
        PED::SET_RELATIONSHIP_BETWEEN_GROUPS(playerRel, playerGrp, groups[i]);
    }
    g_riotApplied = enable;
}

bool wasVehicleRecentlyRioted(Entity veh) {
    for (const auto& v : g_riotedVehs) {
        if (v == veh) return true;
    }
    return false;
}

void markVehicleRioted(Entity veh) {
    if (g_riotedVehs.size() >= 24) g_riotedVehs.erase(g_riotedVehs.begin());
    g_riotedVehs.push_back(veh);
}

void triggerTrafficRiotBurst(Entity playerPed, const Vector3& playerPos) {
    if (!nativeExists(0x58807E9B3CC54789ull) || !nativeExists(0xE5D157829F6B52FEull)) return;

    Entity playerVeh = PED::GET_VEHICLE_PED_IS_USING(playerPed, FALSE);

    for (int i = 0; i < 8; ++i) {
        Vector3 probe = randomOffsetAround(playerPos, 10.0f, g_cfg.chaosRadius, -3.0f, 3.0f);
        Entity ped{};
        if (!PED::GET_CLOSEST_PED(probe, 26.0f, TRUE, TRUE,
                                  reinterpret_cast<Any>(&ped),
                                  TRUE, TRUE, FALSE, -1)) {
            continue;
        }
        if (!entityExists(ped) || ped == playerPed) continue;
        if (nativeExists(0xB24B442EEC7E6F09ull) && ENTITY::IS_ENTITY_A_MISSION_ENTITY(ped)) continue;

        Entity veh = PED::GET_VEHICLE_PED_IS_USING(ped, FALSE);
        if (!entityExists(veh) || veh == playerVeh) continue;
        if (nativeExists(0xB24B442EEC7E6F09ull) && ENTITY::IS_ENTITY_A_MISSION_ENTITY(veh)) continue;
        if (wasVehicleRecentlyRioted(veh)) continue;

        markVehicleRioted(veh);

        constexpr uint32_t kRecklessStyle = 0x000C00ACu;
        if (nativeExists(0x35EFB1C358CE09F7ull)) PED::SET_DRIVER_AGGRESSIVENESS(ped, 1.0f);
        if (nativeExists(0x827750982531E41Cull)) TASK::SET_DRIVE_TASK_DRIVING_STYLE(ped, kRecklessStyle);
        if (nativeExists(0x82CE26F7A3647B42ull)) TASK::SET_DRIVE_TASK_CRUISE_SPEED(ped, 70.0f);
        if (nativeExists(0x460F48B9BFB5A556ull)) TASK::SET_DRIVE_TASK_MAX_CRUISE_SPEED(ped, 90.0f);
        if (nativeExists(0x62CC82FFB7FEBD6Aull)) TASK::TASK_VEHICLE_DRIVE_WANDER(ped, veh, 70.0f, kRecklessStyle, FALSE);
        if (nativeExists(0x9E8DE85AF6188E56ull)) VEHICLE::SET_VEHICLE_FORWARD_SPEED(veh, rngFloat(26.0f, 44.0f), FALSE);

        applyAlarmOrSiren(veh, false);

        uint32_t roll = rngNext() % 5;
        if (roll == 0 && nativeExists(0x7EBEF0D1E7E88C8Dull)) {
            VEHICLE::SET_VEHICLE_TYRE_BURST(veh, rngInt(0, 3), TRUE, 1000.0f);
        } else if (roll == 1 && nativeExists(0x6F3C6EA75E7D4D13ull)) {
            Entity none{};
            VEHICLE::SET_VEHICLE_OUT_OF_CONTROL(veh, TRUE, (rngNext() & 1) != 0, none);
        } else if (roll == 2 && nativeExists(0x5BB297DD3B238BE7ull)) {
            FIRE::START_ENTITY_FIRE(veh, 1.5f, 0, 0);
        } else if (roll == 3 && g_cfg.cityChaos && nativeExists(0x5B6F41FD2C24319Eull)) {
            // Make some drivers bail out of their cars to join the street riot!
            Entity none{};
            TASK::TASK_LEAVE_VEHICLE(ped, veh, 256 /* bail out */, none, 0, 0);
        }
    }
}

void armOrInfectPed(Entity ped) {
    if (nativeExists(0x837128368F5D2EECull)) PED::SET_PED_FLEE_ATTRIBUTES(ped, 0, FALSE);
    if (nativeExists(0xC94D0257389DD3F2ull)) PED::SET_PED_COMBAT_ABILITY(ped, 2);
    if (nativeExists(0x4DC1B684C39F98B8ull)) PED::SET_PED_COMBAT_RANGE(ped, 2);
    if (nativeExists(0xF86A1FE660886B8Cull)) {
        PED::SET_PED_COMBAT_ATTRIBUTES(ped, 46 /* AlwaysFight */, TRUE);
        PED::SET_PED_COMBAT_ATTRIBUTES(ped, 5  /* CanFightArmedPedsWhenNotArmed */, TRUE);
        PED::SET_PED_COMBAT_ATTRIBUTES(ped, 17 /* AlwaysFlee = FALSE */, FALSE);
    }

    if (g_cfg.infectedHorde) {
        // Real Infected Melee Horde: strip ammo, force unarmed fists, sprint!
        if (nativeExists(0x14344DEBE47C3F21ull)) WEAPON::_REMOVE_ALL_PED_AMMO(ped);
        if (nativeExists(0xAB6883F352096D4Dull)) {
            WEAPON::SET_CURRENT_PED_WEAPON(ped, joaat("WEAPON_UNARMED"), TRUE, 0, FALSE, FALSE, 0);
        }
        if (nativeExists(0x5AF5C62EF7A407F0ull)) PED::SET_PED_MOVE_RATE_OVERRIDE(ped, 1.45f);
    } else {
        // Mix ~55% guns and ~45% knives/machetes/bats so NPCs both shoot AND stab each other!
        bool useMelee = (rngNext() % 100) < 45;
        if (useMelee) {
            uint32_t wpn = kRiotMeleeWeapons[rngInt(0, kRiotMeleeCount - 1)];
            giveWeapon(ped, wpn);
            if (nativeExists(0x5AF5C62EF7A407F0ull)) PED::SET_PED_MOVE_RATE_OVERRIDE(ped, 1.18f);
        } else {
            uint32_t wpn = kRiotWeapons[rngInt(0, kRiotWeaponCount - 1)];
            giveWeapon(ped, wpn);
        }
    }
}

// ---- Active Sidewalk Gang War (GTA SA-Style Street Riot inside Chaos Radius) ----
void spawnGangWarWave(const Vector3& playerPos, DWORD now) {
    int cap = maxGangRioters();
    if (static_cast<int>(g_gangRioters.size()) >= cap) return;

    applyRiotRelationships(true);

    // Pick a truly random 360° road/sidewalk anchor around the player inside Chaos Radius (never right in front).
    float minR = std::min(24.0f, g_cfg.chaosRadius * 0.35f);
    float maxR = std::max(minR + 12.0f, g_cfg.chaosRadius * 0.95f);
    float roadHeading = 0.0f;
    Vector3 anchor = findRandomRoadPointAround(playerPos, minR, maxR, &roadHeading);
    if (dist2D(anchor, playerPos) < minR * 0.75f) {
        anchor = randomOffsetAround(playerPos, minR, maxR, 0.0f, 0.0f);
        snapToGround(anchor);
    }

    // Spawn 2 fighters for Faction A on one sidewalk and 2 for Faction B across the street!
    float perpRad = (roadHeading + 90.0f) * (kPi / 180.0f);
    std::vector<Ped> sideA;
    std::vector<Ped> sideB;

    for (int faction = 0; faction < 2; ++faction) {
        float sideSign = (faction == 0) ? 1.0f : -1.0f;
        uint32_t grpHash = (faction == 0) ? joaat("GANG_1") : joaat("GANG_2");

        for (int k = 0; k < 2; ++k) {
            if (static_cast<int>(g_gangRioters.size()) >= cap) break;

            float lateral = rngFloat(5.0f, 9.5f) * sideSign;
            float along   = rngFloat(-7.0f, 7.0f);
            float roadRad = roadHeading * (kPi / 180.0f);

            Vector3 sp = anchor;
            sp.x += std::cos(perpRad) * lateral - std::sin(roadRad) * along;
            sp.y += std::sin(perpRad) * lateral + std::cos(roadRad) * along;
            snapToGround(sp);
            sp.z += 0.6f;

            uint64_t model = (faction == 0)
                ? kGangFactionA[rngInt(0, kGangFactionACount - 1)]
                : kGangFactionB[rngInt(0, kGangFactionBCount - 1)];

            float faceHeading = std::fmod(roadHeading + (faction == 0 ? 270.0f : 90.0f), 360.0f);
            Ped ped{};
            if (!spawnPed(model, sp, faceHeading, &ped) || !entityExists(ped)) continue;

            // Older ViceHook builds spawn peds hidden (IS_ENTITY_VISIBLE = FALSE); force visible!
            if (nativeExists(0x37B27ED0E86B4B03ull)) {
                ENTITY::SET_ENTITY_VISIBLE(ped, TRUE);
            }

            if (nativeExists(0x7D62226D37F58B53ull)) {
                PED::SET_PED_RELATIONSHIP_GROUP_HASH(ped, grpHash);
            }
            armOrInfectPed(ped);

            StreetRioter sr{};
            sr.ped       = ped;
            sr.faction   = faction;
            sr.spawnTime = now;
            g_gangRioters.push_back(sr);

            if (faction == 0) sideA.push_back(ped);
            else              sideB.push_back(ped);
        }
    }

    // Immediately pit Faction A & Faction B directly against each other!
    for (size_t i = 0; i < sideA.size(); ++i) {
        if (!sideB.empty() && nativeExists(0xF8453B7B0E991B7Bull)) {
            TASK::TASK_COMBAT_PED(sideA[i], sideB[i % sideB.size()], 0, 16, 0, 0);
        } else if (nativeExists(0x5D642A687E7D4A9Eull)) {
            TASK::TASK_COMBAT_HATED_TARGETS(sideA[i], anchor, g_cfg.chaosRadius, 0, 0, 0, 0, 0.0f);
        }
    }
    for (size_t i = 0; i < sideB.size(); ++i) {
        if (!sideA.empty() && nativeExists(0xF8453B7B0E991B7Bull)) {
            TASK::TASK_COMBAT_PED(sideB[i], sideA[i % sideA.size()], 0, 16, 0, 0);
        } else if (nativeExists(0x5D642A687E7D4A9Eull)) {
            TASK::TASK_COMBAT_HATED_TARGETS(sideB[i], anchor, g_cfg.chaosRadius, 0, 0, 0, 0, 0.0f);
        }
    }
}

void updateGangWarRioters(const Vector3& playerPos, DWORD now) {
    for (size_t i = 0; i < g_gangRioters.size(); ) {
        auto& sr = g_gangRioters[i];
        if (!entityExists(sr.ped) || now - sr.spawnTime > 65000) {
            deleteEntitySafe(sr.ped);
            g_gangRioters.erase(g_gangRioters.begin() + static_cast<ptrdiff_t>(i));
            continue;
        }
        Vector3 pos = ENTITY::GET_ENTITY_COORDS(sr.ped, TRUE);
        if (dist2D(pos, playerPos) > g_cfg.chaosRadius + 35.0f) {
            deleteEntitySafe(sr.ped);
            g_gangRioters.erase(g_gangRioters.begin() + static_cast<ptrdiff_t>(i));
            continue;
        }
        bool dead = nativeExists(0x18AFB44582A4E077ull) && ENTITY::IS_ENTITY_DEAD(sr.ped) != FALSE;
        if (dead) {
            if (sr.deadTime == 0) sr.deadTime = now;
            if (now - sr.deadTime > 8000) {
                deleteEntitySafe(sr.ped);
                g_gangRioters.erase(g_gangRioters.begin() + static_cast<ptrdiff_t>(i));
                continue;
            }
        } else if (now - sr.lastRetarget >= 1600 && nativeExists(0xF8453B7B0E991B7Bull)) {
            // Keep ~80% of living fighters locked onto the nearest rival NPC; ~20% may aggro player if nearby.
            sr.lastRetarget = now;
            Ped bestEnemy{};
            float bestDist = 1e9f;
            for (const auto& other : g_gangRioters) {
                if (other.ped == sr.ped || !entityExists(other.ped)) continue;
                if (nativeExists(0x18AFB44582A4E077ull) && ENTITY::IS_ENTITY_DEAD(other.ped) != FALSE) continue;
                if (other.faction == sr.faction) continue;
                float d = dist2D(pos, ENTITY::GET_ENTITY_COORDS(other.ped, TRUE));
                if (d < bestDist) {
                    bestDist  = d;
                    bestEnemy = other.ped;
                }
            }
            if (entityExists(bestEnemy)) {
                TASK::TASK_COMBAT_PED(sr.ped, bestEnemy, 0, 16, 0, 0);
            } else if (nativeExists(0x5D642A687E7D4A9Eull)) {
                TASK::TASK_COMBAT_HATED_TARGETS(sr.ped, pos, g_cfg.chaosRadius, 0, 0, 0, 0, 0.0f);
            }
        }
        ++i;
    }
}

bool wasPedRecentlyRioted(Entity ped) {
    for (const auto& p : g_riotedPeds) {
        if (p == ped) return true;
    }
    return false;
}

void markPedRioted(Entity ped) {
    if (g_riotedPeds.size() >= 36) g_riotedPeds.erase(g_riotedPeds.begin());
    g_riotedPeds.push_back(ped);
}

void triggerPedChaosBurst(Entity playerPed, const Vector3& playerPos) {
    if (nativeExists(0x58807E9B3CC54789ull)) {
        const uint32_t kRiotGroups[] = {
            joaat("GANG_1"),
            joaat("GANG_2"),
            joaat("GANG_9"),
            joaat("AMBIENT_GANG_BALLAS"),
        };

        std::vector<Entity> armedBatch;
        // Scan 8 spots around the player so ALL nearby pedestrians grab guns & fight each other!
        for (int i = 0; i < 8; ++i) {
            Vector3 probe = randomOffsetAround(playerPos, 6.0f, g_cfg.chaosRadius * 0.90f, -3.0f, 3.0f);
            Entity ped{};
            if (!PED::GET_CLOSEST_PED(probe, 26.0f, TRUE, TRUE,
                                      reinterpret_cast<Any>(&ped),
                                      TRUE, TRUE, FALSE, -1)) {
                continue;
            }
            if (!entityExists(ped) || ped == playerPed) continue;
            if (nativeExists(0xB24B442EEC7E6F09ull) && ENTITY::IS_ENTITY_A_MISSION_ENTITY(ped)) continue;
            if (nativeExists(0xE5D157829F6B52FEull) && entityExists(PED::GET_VEHICLE_PED_IS_USING(ped, FALSE))) continue;

            if (!wasPedRecentlyRioted(ped)) {
                markPedRioted(ped);

                // Assign alternating hostile riot groups so every ped hates the peds beside them!
                if (nativeExists(0x7D62226D37F58B53ull)) {
                    uint32_t grp = kRiotGroups[g_riotGroupIdx % 4];
                    g_riotGroupIdx = (g_riotGroupIdx + 1) % 4;
                    PED::SET_PED_RELATIONSHIP_GROUP_HASH(ped, grp);
                }

                armOrInfectPed(ped);
                armedBatch.push_back(ped);
            }
        }

        // Pair newly armed rioters directly against each other (or living gang fighters), never the player!
        for (size_t i = 0; i < armedBatch.size(); ++i) {
            Entity a = armedBatch[i];
            if (!nativeExists(0xF8453B7B0E991B7Bull)) continue;
            Entity target{};
            if (armedBatch.size() >= 2) {
                Entity b = armedBatch[(i + 1) % armedBatch.size()];
                if (a != b && entityExists(b)) target = b;
            }
            if (!entityExists(target) && !g_gangRioters.empty()) {
                for (const auto& sr : g_gangRioters) {
                    if (sr.ped != a && entityExists(sr.ped) &&
                        !(nativeExists(0x18AFB44582A4E077ull) && ENTITY::IS_ENTITY_DEAD(sr.ped) != FALSE)) {
                        target = sr.ped;
                        break;
                    }
                }
            }
            if (entityExists(target)) {
                TASK::TASK_COMBAT_PED(a, target, 0, 16, 0, 0);
            }
        }
    }

    if ((rngNext() % 3) == 0) {
        Vector3 boom = randomOffsetAround(playerPos, g_cfg.chaosRadius * 0.55f, g_cfg.chaosRadius * 1.10f, 0.0f, 6.0f);
        snapToGround(boom);
        triggerExplosion(boom, 4 /* DISTANT BLAST */, 1.5f, 0.30f);
    }
}

// ---- Atmosphere, Sky, Dusk Lock, Wind & Survival --------------------------
const char* skyWeatherName(SkyMode m) {
    switch (m) {
        case SkyMode::Thunder:   return "THUNDER";
        case SkyMode::Hurricane: return "HURRICANE";
        case SkyMode::Smog:      return "SMOG";
        case SkyMode::SmoothCycle: {
            static const char* kSkies[] = { "HURRICANE", "THUNDER", "SMOG" };
            return kSkies[g_skyStage % 3];
        }
    }
    return "HURRICANE";
}

void applyAtmosphere(DWORD now) {
    if (g_cfg.apocalypseSky) {
        int curMode = static_cast<int>(g_cfg.skyMode);
        bool needApply = (!g_weatherApplied || g_appliedSkyMode != curMode);
        bool smoothNext = (g_cfg.skyMode == SkyMode::SmoothCycle &&
                           g_weatherApplied &&
                           now - g_lastWeatherMs >= 45000); // smooth blend every 45s

        if (needApply || smoothNext) {
            if (smoothNext) g_skyStage = (g_skyStage + 1) % 3;
            g_lastWeatherMs  = now;
            g_appliedSkyMode = curMode;
            g_weatherApplied = true;
            if (nativeExists(0x01F6A4A5A6E8B0E5ull)) {
                // Exact ViceMenu flags (p1=TRUE, p2=FALSE, p3=TRUE) with smooth transition time so Hurricane/Smog/Thunder apply reliably without jumping!
                float blendSec = smoothNext ? 18.0f : 6.0f;
                MISC::SET_WEATHER_TYPE(joaat(skyWeatherName(g_cfg.skyMode)), TRUE, FALSE, TRUE, blendSec, FALSE, FALSE);
            }
        }
        DWORD lightInterval = static_cast<DWORD>(5500.0f * intensityMultiplier());
        if (now - g_lastLightMs >= lightInterval) {
            g_lastLightMs = now;
            if (nativeExists(0xAEF05F7FC9624A4Dull)) MISC::FORCE_LIGHTNING_FLASH();
        }
    } else if (g_weatherApplied) {
        if (nativeExists(0xECE1B51627A201A3ull)) MISC::CLEAR_WEATHER_TYPE_PERSIST();
        g_weatherApplied = false;
        g_appliedSkyMode = -1;
    }

    if (g_cfg.blackoutMode) {
        if (nativeExists(0x953D811632D7B1D0ull)) GRAPHICS::_DISABLE_FAR_ARTIFICIAL_LIGHTS(TRUE);
        if (nativeExists(0x04D21127C5AD3A60ull)) CLOCK::SET_CLOCK_TIME(23, 30, 0, FALSE);
        if (nativeExists(0x6D40C881B2E5A6F3ull)) CLOCK::PAUSE_CLOCK(TRUE, FALSE);
        g_blackoutApplied = true;
        g_clockPaused     = true;
    } else {
        if (g_blackoutApplied) {
            if (nativeExists(0x953D811632D7B1D0ull)) GRAPHICS::_DISABLE_FAR_ARTIFICIAL_LIGHTS(FALSE);
            g_blackoutApplied = false;
        }
        if (g_cfg.duskLock) {
            if (nativeExists(0x04D21127C5AD3A60ull)) CLOCK::SET_CLOCK_TIME(20, 30, 0, FALSE);
            if (nativeExists(0x6D40C881B2E5A6F3ull)) CLOCK::PAUSE_CLOCK(TRUE, FALSE);
            g_clockPaused = true;
        } else if (g_clockPaused) {
            if (nativeExists(0x6D40C881B2E5A6F3ull)) CLOCK::PAUSE_CLOCK(FALSE, FALSE);
            g_clockPaused = false;
        }
    }

    if (g_cfg.hurricaneDebris) {
        if (nativeExists(0x23FB56602FF3D27Dull)) MISC::SET_WIND_SPEED(12.0f);
        if (nativeExists(0xA0A82DD5D52BBF6Eull)) MISC::SET_WIND_DIRECTION(g_windAngle);
        g_windApplied = true;
    } else if (g_windApplied) {
        if (nativeExists(0x23FB56602FF3D27Dull)) MISC::SET_WIND_SPEED(0.0f);
        g_windApplied = false;
    }

    if (g_cfg.earthquakeShake && now >= g_nextQuakeMs) {
        triggerCamShake(rngFloat(0.25f, 0.70f));
        g_nextQuakeMs = now + static_cast<DWORD>(rngFloat(4000.0f, 8500.0f) * intensityMultiplier());
    }
}

void protectCompanionPed(Entity target) {
    if (!target.valid()) return;
    if (nativeExists(0x3BD903475A3C78C9ull)) ENTITY::SET_ENTITY_INVINCIBLE(target, TRUE);
}

void applySurvivalHelpers(Entity playerPed) {
    if (nativeExists(0x3BD903475A3C78C9ull)) {
        if (g_cfg.playerGodMode) {
            ENTITY::SET_ENTITY_INVINCIBLE(playerPed, TRUE);
            g_godWasApplied = true;
        } else if (g_godWasApplied) {
            ENTITY::SET_ENTITY_INVINCIBLE(playerPed, FALSE);
            g_godWasApplied = false;
        }
    }

    if (!g_cfg.protectCompanion) return;

    if (nativeExists(0x4B18598A0E9D1ECCull)) {
        Entity grp = PED::GET_PED_GROUP_INDEX(playerPed);
        if (grp.valid()) {
            if (nativeExists(0x2A016C13A3319724ull)) {
                Entity leader = PED::GET_PED_AS_GROUP_LEADER(grp);
                if (leader.valid() && leader != playerPed) protectCompanionPed(leader);
            }
            if (nativeExists(0x30DC1268AEBAAB7Cull)) {
                for (int i = 0; i < 8; ++i) {
                    Entity m = PED::GET_PED_AS_GROUP_MEMBER(grp, i);
                    if (m.valid() && m != playerPed) protectCompanionPed(m);
                }
            }
        }
    }

    if (nativeExists(0x6C660BB25792A0F9ull) &&
        nativeExists(0x58807E9B3CC54789ull) &&
        nativeExists(0xB24B442EEC7E6F09ull)) {
        Vector3 pos = ENTITY::GET_ENTITY_COORDS(playerPed, TRUE);
        Entity closest{};
        if (PED::GET_CLOSEST_PED(pos, 250.0f, TRUE, TRUE,
                                 reinterpret_cast<Any>(&closest),
                                 TRUE, TRUE, FALSE, -1)) {
            if (closest.valid() && closest != playerPed &&
                ENTITY::IS_ENTITY_A_MISSION_ENTITY(closest)) {
                protectCompanionPed(closest);
            }
        }
    }
}

void stopAllChaos(const Vector3& playerPos, bool havePlayer) {
    g_cfg.enabled = false;
    applyRiotRelationships(false);
    for (auto& fp : g_planes)      deleteEntitySafe(fp.veh);
    for (auto& fm : g_meteors)     deleteEntitySafe(fm.obj);
    for (auto& rw : g_wrecks)      deleteEntitySafe(rw.veh);
    for (auto& wd : g_debris)      deleteEntitySafe(wd.obj);
    for (auto& sr : g_gangRioters) deleteEntitySafe(sr.ped);
    g_planes.clear();
    g_meteors.clear();
    g_burnSpots.clear();
    g_wrecks.clear();
    g_debris.clear();
    g_gangRioters.clear();
    g_riotedVehs.clear();
    g_riotedPeds.clear();
    g_weatherApplied = false;
    g_appliedSkyMode = -1;

    if (havePlayer && nativeExists(0x42BDE8F724C70DB8ull)) {
        FIRE::STOP_FIRE_IN_RANGE(playerPos, g_cfg.chaosRadius + 120.0f);
    }
    if (nativeExists(0xECE1B51627A201A3ull)) MISC::CLEAR_WEATHER_TYPE_PERSIST();
    if (g_blackoutApplied && nativeExists(0x953D811632D7B1D0ull)) {
        GRAPHICS::_DISABLE_FAR_ARTIFICIAL_LIGHTS(FALSE);
        g_blackoutApplied = false;
    }
    if (g_clockPaused && nativeExists(0x6D40C881B2E5A6F3ull)) {
        CLOCK::PAUSE_CLOCK(FALSE, FALSE);
        g_clockPaused = false;
    }
    if (g_windApplied && nativeExists(0x23FB56602FF3D27Dull)) {
        MISC::SET_WIND_SPEED(0.0f);
        g_windApplied = false;
    }
    showNotification("ApocalypseHook: Apocalypse stopped & cleaned up");
}

// ---- Clean Submenu System -------------------------------------------------
int currentPageCount() {
    switch (g_menuPage) {
        case MenuPage::Main:         return 10;
        case MenuPage::Presets:      return 5;
        case MenuPage::QuickActions: return 6;
        case MenuPage::Disasters:    return 6;
        case MenuPage::Riot:         return 5;
        case MenuPage::Atmosphere:   return 4;
        case MenuPage::Survival:     return 2;
    }
    return 10;
}

const char* currentPageTitle() {
    switch (g_menuPage) {
        case MenuPage::Main:         return "MAIN MENU";
        case MenuPage::Presets:      return "MAIN > SCENARIO PRESETS";
        case MenuPage::QuickActions: return "MAIN > QUICK ACTIONS";
        case MenuPage::Disasters:    return "MAIN > DISASTERS & FIRE";
        case MenuPage::Riot:         return "MAIN > RIOT & GANG WAR";
        case MenuPage::Atmosphere:   return "MAIN > SKY & ATMOSPHERE";
        case MenuPage::Survival:     return "MAIN > PLAYER & SURVIVAL";
    }
    return "MAIN MENU";
}

void applyPreset(int presetIdx) {
    // 0: Full End-Times, 1: Sidewalk Gang War, 2: Zombie Outbreak, 3: Meteor Storm, 4: Hellfire Night
    g_cfg.enabled         = true;
    g_cfg.forwardCone     = false;
    g_cfg.alarmsAndSirens = true;
    switch (presetIdx) {
        case 0: // Full End-Times
            g_cfg.fallingPlanes   = true;
            g_cfg.meteorShower    = true;
            g_cfg.worldFires      = true;
            g_cfg.burningWrecks   = true;
            g_cfg.hurricaneDebris = true;
            g_cfg.trafficRiot     = true;
            g_cfg.cityChaos       = true;
            g_cfg.gangWar         = true;
            g_cfg.infectedHorde   = false;
            g_cfg.apocalypseSky   = true;
            g_cfg.skyMode         = SkyMode::SmoothCycle;
            g_cfg.duskLock        = false;
            g_cfg.blackoutMode    = false;
            g_cfg.earthquakeShake = true;
            showNotification("Preset: Full End-Times ACTIVE!");
            break;
        case 1: // Sidewalk Gang War (GTA SA Riot)
            g_cfg.fallingPlanes   = false;
            g_cfg.meteorShower    = false;
            g_cfg.worldFires      = true;
            g_cfg.burningWrecks   = true;
            g_cfg.hurricaneDebris = false;
            g_cfg.trafficRiot     = true;
            g_cfg.cityChaos       = true;
            g_cfg.gangWar         = true;
            g_cfg.infectedHorde   = false;
            g_cfg.apocalypseSky   = true;
            g_cfg.skyMode         = SkyMode::Smog;
            g_cfg.duskLock        = false;
            g_cfg.blackoutMode    = false;
            g_cfg.earthquakeShake = false;
            g_reqSpawnGangWar     = true;
            showNotification("Preset: Sidewalk Gang War ACTIVE!");
            break;
        case 2: // Zombie Outbreak
            g_cfg.fallingPlanes   = false;
            g_cfg.meteorShower    = false;
            g_cfg.worldFires      = true;
            g_cfg.burningWrecks   = true;
            g_cfg.hurricaneDebris = false;
            g_cfg.trafficRiot     = true;
            g_cfg.cityChaos       = true;
            g_cfg.gangWar         = true;
            g_cfg.infectedHorde   = true;
            g_cfg.apocalypseSky   = true;
            g_cfg.skyMode         = SkyMode::Smog;
            g_cfg.duskLock        = false;
            g_cfg.blackoutMode    = true;
            g_cfg.earthquakeShake = false;
            g_reqSpawnGangWar     = true;
            showNotification("Preset: Zombie Outbreak ACTIVE!");
            break;
        case 3: // Meteor Storm
            g_cfg.fallingPlanes   = true;
            g_cfg.meteorShower    = true;
            g_cfg.worldFires      = true;
            g_cfg.burningWrecks   = true;
            g_cfg.hurricaneDebris = true;
            g_cfg.trafficRiot     = true;
            g_cfg.cityChaos       = false;
            g_cfg.gangWar         = false;
            g_cfg.infectedHorde   = false;
            g_cfg.apocalypseSky   = true;
            g_cfg.skyMode         = SkyMode::Thunder;
            g_cfg.duskLock        = true;
            g_cfg.blackoutMode    = false;
            g_cfg.earthquakeShake = true;
            g_reqSpawnMeteor      = true;
            showNotification("Preset: Meteor Storm ACTIVE!");
            break;
        case 4: // Hellfire Night
            g_cfg.fallingPlanes   = true;
            g_cfg.meteorShower    = true;
            g_cfg.worldFires      = true;
            g_cfg.burningWrecks   = true;
            g_cfg.hurricaneDebris = true;
            g_cfg.trafficRiot     = true;
            g_cfg.cityChaos       = true;
            g_cfg.gangWar         = true;
            g_cfg.infectedHorde   = false;
            g_cfg.apocalypseSky   = true;
            g_cfg.skyMode         = SkyMode::Hurricane;
            g_cfg.duskLock        = false;
            g_cfg.blackoutMode    = true;
            g_cfg.earthquakeShake = true;
            g_reqIgniteArea       = true;
            showNotification("Preset: Hellfire Night ACTIVE!");
            break;
        default: break;
    }
}

void openSubmenu(MenuPage page) {
    g_mainSelected = g_selected;
    g_menuPage     = page;
    g_selected     = 0;
}

const char* intensityName(Intensity v) {
    switch (v) {
        case Intensity::Low:     return "Low";
        case Intensity::Medium:  return "Medium";
        case Intensity::High:    return "High";
        case Intensity::Extreme: return "EXTREME";
    }
    return "High";
}

const char* skyModeLabel() {
    if (!g_cfg.apocalypseSky) return "OFF";
    switch (g_cfg.skyMode) {
        case SkyMode::Thunder:     return "Thunder";
        case SkyMode::Hurricane:   return "Hurricane";
        case SkyMode::Smog:        return "Smog";
        case SkyMode::SmoothCycle: return "Smooth Cycle";
    }
    return "Smooth Cycle";
}

void handleMenuAdjust(int dir) {
    switch (g_menuPage) {
        case MenuPage::Main:
            switch (g_selected) {
                case 0:
                    g_cfg.enabled = !g_cfg.enabled;
                    if (!g_cfg.enabled) g_reqStopAll = true;
                    else showNotification("ApocalypseHook: APOCALYPSE ACTIVE!");
                    break;
                case 1: {
                    int v = (static_cast<int>(g_cfg.intensity) + dir + 4) % 4;
                    g_cfg.intensity = static_cast<Intensity>(v);
                    break;
                }
                case 2:
                    g_cfg.chaosRadius = std::clamp(g_cfg.chaosRadius + dir * 15.0f, 40.0f, 160.0f);
                    break;
                default: break;
            }
            break;

        case MenuPage::Disasters:
            switch (g_selected) {
                case 0: g_cfg.fallingPlanes   = !g_cfg.fallingPlanes; break;
                case 1: g_cfg.meteorShower    = !g_cfg.meteorShower; break;
                case 2: g_cfg.worldFires      = !g_cfg.worldFires; break;
                case 3: g_cfg.burningWrecks   = !g_cfg.burningWrecks; break;
                case 4: g_cfg.hurricaneDebris = !g_cfg.hurricaneDebris; break;
                case 5: g_cfg.forwardCone     = !g_cfg.forwardCone; break;
                default: break;
            }
            break;

        case MenuPage::Riot:
            switch (g_selected) {
                case 0: g_cfg.gangWar         = !g_cfg.gangWar; break;
                case 1: g_cfg.trafficRiot     = !g_cfg.trafficRiot; break;
                case 2: g_cfg.alarmsAndSirens = !g_cfg.alarmsAndSirens; break;
                case 3: g_cfg.cityChaos       = !g_cfg.cityChaos;
                        if (!g_cfg.cityChaos && !g_cfg.gangWar) applyRiotRelationships(false);
                        break;
                case 4: g_cfg.infectedHorde   = !g_cfg.infectedHorde; break;
                default: break;
            }
            break;

        case MenuPage::Atmosphere:
            switch (g_selected) {
                case 0: {
                    int state = g_cfg.apocalypseSky ? static_cast<int>(g_cfg.skyMode) : 4;
                    state = (state + dir + 5) % 5;
                    if (state == 4) {
                        g_cfg.apocalypseSky = false;
                    } else {
                        g_cfg.apocalypseSky = true;
                        g_cfg.skyMode = static_cast<SkyMode>(state);
                    }
                    break;
                }
                case 1: g_cfg.blackoutMode    = !g_cfg.blackoutMode; break;
                case 2: g_cfg.duskLock        = !g_cfg.duskLock; break;
                case 3: g_cfg.earthquakeShake = !g_cfg.earthquakeShake; break;
                default: break;
            }
            break;

        case MenuPage::Survival:
            switch (g_selected) {
                case 0: g_cfg.playerGodMode    = !g_cfg.playerGodMode; break;
                case 1: g_cfg.protectCompanion = !g_cfg.protectCompanion; break;
                default: break;
            }
            break;

        case MenuPage::Presets:
        case MenuPage::QuickActions:
            break;
    }
}

void handleMenuEnter() {
    switch (g_menuPage) {
        case MenuPage::Main:
            switch (g_selected) {
                case 3: openSubmenu(MenuPage::Presets);      break;
                case 4: openSubmenu(MenuPage::QuickActions); break;
                case 5: openSubmenu(MenuPage::Disasters);    break;
                case 6: openSubmenu(MenuPage::Riot);         break;
                case 7: openSubmenu(MenuPage::Atmosphere);   break;
                case 8: openSubmenu(MenuPage::Survival);     break;
                case 9: saveConfig();                        break;
                default: handleMenuAdjust(1);                break;
            }
            break;

        case MenuPage::Presets:
            applyPreset(g_selected);
            break;

        case MenuPage::QuickActions:
            switch (g_selected) {
                case 0:
                    g_reqSpawnGangWar = true;
                    showNotification("ApocalypseHook: Spawning Sidewalk Gang War!");
                    break;
                case 1:
                    g_reqSpawnPlane = true;
                    showNotification("ApocalypseHook: Plane flying in to crash on road!");
                    break;
                case 2:
                    g_reqSpawnMeteor = true;
                    showNotification("ApocalypseHook: Meteor incoming!");
                    break;
                case 3:
                    g_reqIgniteArea = true;
                    showNotification("ApocalypseHook: Igniting nearby road/trees/building!");
                    break;
                case 4:
                    g_reqSpawnWreck = true;
                    showNotification("ApocalypseHook: Spawning burning road wreck!");
                    break;
                case 5:
                    g_reqStopAll = true;
                    break;
                default: break;
            }
            break;

        default:
            handleMenuAdjust(1);
            break;
    }
}

void drawMenu() {
    if (!g_menuOpen) return;

    const int count = currentPageCount();
    if (g_selected >= count) g_selected = 0;

    const float x = 0.025f;
    const float y = 0.05f;
    const float w = 0.29f;
    const float headerH = 0.046f;
    const float subH    = 0.024f;
    const float rowH    = 0.030f;

    // Header
    drawRect(x, y, w, headerH, 0x6E1414EE);
    drawText("APOCALYPSE HOOK", x + 0.010f, y + 0.011f, 0.022f, 0xFFFFFFFF, 0);
    drawText(g_cfg.enabled ? "ACTIVE" : "IDLE", x + w - 0.010f, y + 0.014f, 0.016f,
             g_cfg.enabled ? 0xFF7B54FF : 0xB89898FF, 2);

    // Breadcrumb & live status bar
    char sub[128];
    std::snprintf(sub, sizeof(sub), "%s   (%d/%d)", currentPageTitle(), g_selected + 1, count);
    drawRect(x, y + headerH, w, subH, 0x2B0909E8);
    drawText(sub, x + 0.010f, y + headerH + 0.004f, 0.0135f, 0xFFB8A8FF, 0);

    float curY = y + headerH + subH;
    for (int i = 0; i < count; ++i) {
        bool sel = (i == g_selected);
        drawRect(x, curY, w, rowH, sel ? 0xC0392BE8 : 0x150B0BD8);

        const char* label = "";
        char val[64] = "";

        switch (g_menuPage) {
            case MenuPage::Main:
                switch (i) {
                    case 0: label = "Apocalypse Mode";    std::snprintf(val, sizeof(val), "< %s >", g_cfg.enabled ? "ON" : "OFF"); break;
                    case 1: label = "Chaos Intensity";    std::snprintf(val, sizeof(val), "< %s >", intensityName(g_cfg.intensity)); break;
                    case 2: label = "Local Chaos Radius"; std::snprintf(val, sizeof(val), "< %d m >", static_cast<int>(g_cfg.chaosRadius)); break;
                    case 3: label = "Scenario Presets";   std::snprintf(val, sizeof(val), ">"); break;
                    case 4: label = "Quick Actions";      std::snprintf(val, sizeof(val), ">"); break;
                    case 5: label = "Disasters & Fire";   std::snprintf(val, sizeof(val), ">"); break;
                    case 6: label = "Riot & Gang War";    std::snprintf(val, sizeof(val), ">"); break;
                    case 7: label = "Sky & Atmosphere";   std::snprintf(val, sizeof(val), ">"); break;
                    case 8: label = "Player & Survival";  std::snprintf(val, sizeof(val), ">"); break;
                    case 9: label = "Save Settings";      std::snprintf(val, sizeof(val), "[INI]"); break;
                }
                break;

            case MenuPage::Presets:
                switch (i) {
                    case 0: label = "Full End-Times";     std::snprintf(val, sizeof(val), "[Apply]"); break;
                    case 1: label = "Sidewalk Gang War";  std::snprintf(val, sizeof(val), "[Apply]"); break;
                    case 2: label = "Zombie Outbreak";    std::snprintf(val, sizeof(val), "[Apply]"); break;
                    case 3: label = "Meteor Storm";       std::snprintf(val, sizeof(val), "[Apply]"); break;
                    case 4: label = "Hellfire Night";     std::snprintf(val, sizeof(val), "[Apply]"); break;
                }
                break;

            case MenuPage::QuickActions:
                switch (i) {
                    case 0: label = "Spawn Sidewalk Gang War";    std::snprintf(val, sizeof(val), "[Run]"); break;
                    case 1: label = "Send Crashing Plane";        std::snprintf(val, sizeof(val), "[Run]"); break;
                    case 2: label = "Drop Burning Meteor";        std::snprintf(val, sizeof(val), "[Run]"); break;
                    case 3: label = "Ignite Road / Trees / Bldg"; std::snprintf(val, sizeof(val), "[Run]"); break;
                    case 4: label = "Spawn Burning Car Wreck";    std::snprintf(val, sizeof(val), "[Run]"); break;
                    case 5: label = "Stop All Chaos / Reset";     std::snprintf(val, sizeof(val), "[Reset]"); break;
                }
                break;

            case MenuPage::Disasters:
                switch (i) {
                    case 0: label = "Falling Planes (To Road)";   std::snprintf(val, sizeof(val), "< %s >", g_cfg.fallingPlanes ? "ON" : "OFF"); break;
                    case 1: label = "Meteor / Comet Shower";      std::snprintf(val, sizeof(val), "< %s >", g_cfg.meteorShower ? "ON" : "OFF"); break;
                    case 2: label = "Road / Tree / Bldg Fires";   std::snprintf(val, sizeof(val), "< %s >", g_cfg.worldFires ? "ON" : "OFF"); break;
                    case 3: label = "Burning Road Wrecks";        std::snprintf(val, sizeof(val), "< %s >", g_cfg.burningWrecks ? "ON" : "OFF"); break;
                    case 4: label = "Hurricane Wind & Debris";    std::snprintf(val, sizeof(val), "< %s >", g_cfg.hurricaneDebris ? "ON" : "OFF"); break;
                    case 5: label = "Forward-Cone Spawning";      std::snprintf(val, sizeof(val), "< %s >", g_cfg.forwardCone ? "ON" : "OFF"); break;
                }
                break;

            case MenuPage::Riot:
                switch (i) {
                    case 0: label = "Sidewalk Gang War";          std::snprintf(val, sizeof(val), "< %s >", g_cfg.gangWar ? "ON" : "OFF"); break;
                    case 1: label = "Traffic Riot (+ Bailouts)";  std::snprintf(val, sizeof(val), "< %s >", g_cfg.trafficRiot ? "ON" : "OFF"); break;
                    case 2: label = "Car Alarms & Sirens";        std::snprintf(val, sizeof(val), "< %s >", g_cfg.alarmsAndSirens ? "ON" : "OFF"); break;
                    case 3: label = "NPC Street Gun Riot";        std::snprintf(val, sizeof(val), "< %s >", g_cfg.cityChaos ? "ON" : "OFF"); break;
                    case 4: label = "Infected Melee Horde";       std::snprintf(val, sizeof(val), "< %s >", g_cfg.infectedHorde ? "ON" : "OFF"); break;
                }
                break;

            case MenuPage::Atmosphere:
                switch (i) {
                    case 0: label = "Apocalypse Sky";             std::snprintf(val, sizeof(val), "< %s >", skyModeLabel()); break;
                    case 1: label = "Blackout / Power Outage";    std::snprintf(val, sizeof(val), "< %s >", g_cfg.blackoutMode ? "ON" : "OFF"); break;
                    case 2: label = "Lock Dusk / Night (20:30)";  std::snprintf(val, sizeof(val), "< %s >", g_cfg.duskLock ? "ON" : "OFF"); break;
                    case 3: label = "Earthquake Shake";           std::snprintf(val, sizeof(val), "< %s >", g_cfg.earthquakeShake ? "ON" : "OFF"); break;
                }
                break;

            case MenuPage::Survival:
                switch (i) {
                    case 0: label = "Player God Mode";            std::snprintf(val, sizeof(val), "< %s >", g_cfg.playerGodMode ? "ON" : "OFF"); break;
                    case 1: label = "Protect Companion";          std::snprintf(val, sizeof(val), "< %s >", g_cfg.protectCompanion ? "ON" : "OFF"); break;
                }
                break;
        }

        uint32_t textCol = sel ? 0xFFFFFFFF : 0xF0DFDFFF;
        uint32_t valCol  = sel ? 0xFFF2A6FF : 0xFF9F7AFF;
        drawText(label, x + 0.010f, curY + 0.006f, 0.016f, textCol, 0);
        drawText(val,   x + w - 0.010f, curY + 0.006f, 0.016f, valCol, 2);
        curY += rowH;
    }

    drawRect(x, curY, w, 0.024f, 0x2B0909E8);
    const char* footer = (g_menuPage == MenuPage::Main)
        ? "Enter: Open | Ctrl+7: Close | Ctrl+9: Toggle"
        : "Enter: Toggle | Backspace: Back | Ctrl+9: Toggle";
    drawText(footer, x + 0.010f, curY + 0.004f, 0.0135f, 0xD4A8A8FF, 0);
}

// ---- Keyboard / Pad input -------------------------------------------------
void onKey(DWORD key, WORD, BYTE, BOOL, BOOL, BOOL wasDownBefore, BOOL isUpNow) {
    if (isUpNow) return;

    const bool ctrlDown = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
    if (!wasDownBefore && ctrlDown && (key == '7' || key == VK_NUMPAD7)) {
        g_pendingAction = UiAction::ToggleMenu;
        return;
    }
    if (!wasDownBefore && ctrlDown && (key == '9' || key == VK_NUMPAD9)) {
        g_pendingAction = UiAction::QuickToggle;
        return;
    }

    if (!wasDownBefore && key == VK_GAMEPAD_DPAD_DOWN) {
        VhPad pad{};
        if (getPadState(&pad) && (pad.buttons & 0x0200)) {
            g_pendingAction = UiAction::ToggleMenu;
            return;
        }
    }

    if (!g_menuOpen) return;

    switch (key) {
        case VK_UP:
        case VK_GAMEPAD_DPAD_UP:    g_pendingAction = UiAction::Up; break;
        case VK_DOWN:
        case VK_GAMEPAD_DPAD_DOWN:  g_pendingAction = UiAction::Down; break;
        case VK_LEFT:
        case VK_GAMEPAD_DPAD_LEFT:  g_pendingAction = UiAction::Left; break;
        case VK_RIGHT:
        case VK_GAMEPAD_DPAD_RIGHT: g_pendingAction = UiAction::Right; break;
        case VK_RETURN:
        case VK_GAMEPAD_A:
            if (!wasDownBefore) g_pendingAction = UiAction::Enter;
            break;
        case VK_BACK:
        case VK_ESCAPE:
        case VK_GAMEPAD_B:
            if (!wasDownBefore) g_pendingAction = UiAction::Back;
            break;
        default: break;
    }
}

void processPendingAction() {
    UiAction act = g_pendingAction;
    g_pendingAction = UiAction::None;
    switch (act) {
        case UiAction::ToggleMenu:
            g_menuOpen = !g_menuOpen;
            if (g_menuOpen) {
                g_menuPage = MenuPage::Main;
                g_selected = g_mainSelected;
            }
            break;
        case UiAction::QuickToggle:
            if (!g_cfg.enabled) {
                g_cfg.enabled = true;
                showNotification("ApocalypseHook: APOCALYPSE STARTED!");
            } else {
                g_reqStopAll = true;
            }
            break;
        case UiAction::Up: {
            int n = currentPageCount();
            g_selected = (g_selected - 1 + n) % n;
            break;
        }
        case UiAction::Down: {
            int n = currentPageCount();
            g_selected = (g_selected + 1) % n;
            break;
        }
        case UiAction::Left:
            handleMenuAdjust(-1);
            break;
        case UiAction::Right:
            handleMenuAdjust(1);
            break;
        case UiAction::Enter:
            handleMenuEnter();
            break;
        case UiAction::Back:
            if (g_menuPage != MenuPage::Main) {
                g_menuPage = MenuPage::Main;
                g_selected = g_mainSelected;
            } else {
                g_menuOpen = false;
            }
            break;
        case UiAction::None:
            break;
    }
}

// Dedicated UI fiber: zero blinking.
void uiMain() {
    for (;;) {
        processPendingAction();
        if (g_menuOpen) {
            if (g_cfg.blockMenuInput) {
                blockGameKey(VK_UP);
                blockGameKey(VK_DOWN);
                blockGameKey(VK_LEFT);
                blockGameKey(VK_RIGHT);
                blockGameKey(VK_RETURN);
                blockGameKey(VK_BACK);
                blockGameKey(VK_ESCAPE);
                blockGameInput(VH_BLOCK_PAD_NAV);
            }
            drawMenu();
        }
        WAIT(0);
    }
}

void scriptMain() {
    g_rngState ^= GetTickCount();
    g_windAngle = rngFloat(0.0f, 2.0f * kPi);
    loadConfig();
    showNotification("ApocalypseHook loaded — Press Ctrl+7 for menu (Ctrl+9 quick toggle)");

    for (;;) {
        DWORD now = GetTickCount();
        Entity playerPed{};
        Vector3 playerPos{};
        bool havePlayer = false;

        if (nativeExists(0x6471F11FF69D8A77ull)) {
            playerPed = PLAYER::PLAYER_PED_ID();
            if (playerPed.valid() && nativeExists(0x6C660BB25792A0F9ull)) {
                playerPos = ENTITY::GET_ENTITY_COORDS(playerPed, TRUE);
                havePlayer = true;
            }
        }

        if (havePlayer) {
            updateCameraForwardAngle(playerPed);
        }

        if (g_reqStopAll) {
            g_reqStopAll = false;
            stopAllChaos(playerPos, havePlayer);
        }
        if (havePlayer && g_reqSpawnGangWar) {
            g_reqSpawnGangWar = false;
            spawnGangWarWave(playerPos, now);
        }
        if (havePlayer && g_reqSpawnPlane) {
            g_reqSpawnPlane = false;
            spawnCrashingPlane(playerPos, now);
        }
        if (havePlayer && g_reqSpawnMeteor) {
            g_reqSpawnMeteor = false;
            spawnFallingMeteor(playerPos, now);
        }
        if (havePlayer && g_reqIgniteArea) {
            g_reqIgniteArea = false;
            igniteWorldFire(playerPed, playerPos, now);
        }
        if (havePlayer && g_reqSpawnWreck) {
            g_reqSpawnWreck = false;
            spawnBurningWreck(playerPos, now);
        }

        if (havePlayer) {
            applySurvivalHelpers(playerPed);
            updateFallingPlanes(playerPos, now);
            updateWorldFires(playerPos, now);
            updateBurningWrecks(playerPos, now);
            updateWindDebris(playerPos, now);
            updateGangWarRioters(playerPos, now);
        }
        updateFallingMeteors(now);

        if (g_cfg.enabled && havePlayer) {
            const float mul = intensityMultiplier();

            if (g_cfg.fallingPlanes && now >= g_nextPlaneMs) {
                spawnCrashingPlane(playerPos, now);
                if (g_cfg.intensity == Intensity::Extreme && (rngNext() % 2) == 0) {
                    // Extreme mode: occasional twin crashing planes from different sky angles!
                    spawnCrashingPlane(playerPos, now);
                }
                g_nextPlaneMs = now + static_cast<DWORD>(
                    (g_cfg.intensity == Intensity::Extreme)
                        ? rngFloat(1500.0f, 3000.0f)
                        : rngFloat(4500.0f, 8500.0f) * mul);
            }

            if (g_cfg.meteorShower && now >= g_nextMeteorMs) {
                spawnFallingMeteor(playerPos, now);
                g_nextMeteorMs = now + static_cast<DWORD>(rngFloat(1800.0f, 4000.0f) * mul);
            }

            if (g_cfg.trafficRiot && now >= g_nextTrafficMs) {
                triggerTrafficRiotBurst(playerPed, playerPos);
                g_nextTrafficMs = now + static_cast<DWORD>(rngFloat(900.0f, 1700.0f) * mul);
            }

            if (g_cfg.worldFires && now >= g_nextFireMs) {
                igniteWorldFire(playerPed, playerPos, now);
                g_nextFireMs = now + static_cast<DWORD>(rngFloat(1600.0f, 3400.0f) * mul);
            }

            if (g_cfg.burningWrecks && now >= g_nextWreckMs) {
                spawnBurningWreck(playerPos, now);
                g_nextWreckMs = now + static_cast<DWORD>(rngFloat(5000.0f, 9500.0f) * mul);
            }

            if (g_cfg.hurricaneDebris && now >= g_nextDebrisMs) {
                spawnWindDebris(playerPos, now);
                g_nextDebrisMs = now + static_cast<DWORD>(rngFloat(2600.0f, 5200.0f) * mul);
            }

            if (g_cfg.cityChaos) {
                applyRiotRelationships(true);
                if (now >= g_nextChaosMs) {
                    triggerPedChaosBurst(playerPed, playerPos);
                    g_nextChaosMs = now + static_cast<DWORD>(rngFloat(1800.0f, 3600.0f) * mul);
                }
            }

            if (g_cfg.gangWar && now >= g_nextGangMs) {
                spawnGangWarWave(playerPos, now);
                g_nextGangMs = now + static_cast<DWORD>(rngFloat(3500.0f, 6500.0f) * mul);
            }

            applyAtmosphere(now);
        }

        WAIT(0);
    }
}

void onUnload() {
    Vector3 zero{};
    stopAllChaos(zero, false);
}

} // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        g_module = module;
        buildIniPath(module);
        scriptRegister(module, uiMain);
        scriptRegister(module, scriptMain);
        keyboardHandlerRegister(onKey);
        if (HMODULE vh = GetModuleHandleW(L"ViceHook.dll")) {
            using FnUnloadReg = void (*)(HMODULE, void (*)());
            if (auto fn = reinterpret_cast<FnUnloadReg>(GetProcAddress(vh, "unloadHandlerRegister"))) {
                fn(module, onUnload);
            }
        }
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(onKey);
        scriptUnregister(module);
    }
    return TRUE;
}
