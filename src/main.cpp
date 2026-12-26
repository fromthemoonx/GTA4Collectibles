// GTA4Collectibles - shows uncollected pigeons, seagulls and stunt jumps on the GTA IV map.
// Target: GTA IV 1.0.4.0, 1.0.7.0 and 1.0.8.0, and The Complete Edition 1.2.0.x (32-bit .asi plugin).
// SPDX-License-Identifier: GPL-3.0-only

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <share.h>
#include <string>
#include <vector>

#include "positions.h"

namespace {

// ---------------------------------------------------------------- log

std::string g_basePath; // full path of this plugin, without the extension

void Log(const char* format, ...)
{
    static FILE* file = nullptr;
    if (!file && !(file = _fsopen((g_basePath + ".log").c_str(), "w", _SH_DENYWR))) // readable while the game runs
        return;
    va_list args;
    va_start(args, format);
    vfprintf(file, format, args);
    va_end(args);
    fputc('\n', file);
    fflush(file);
}

// ---------------------------------------------------------------- settings

struct Category
{
    int toggleKey; // 0: none
    bool visible;
    bool keyDown;
    int sprite;
    int colour;
    float scale;
};

struct Settings
{
    bool shortRange;
    Category birds;
    Category jumps;
} g_settings;

int ReadInt(const char* section, const char* key, int fallback)
{
    return static_cast<int>(GetPrivateProfileIntA(section, key, fallback, (g_basePath + ".ini").c_str()));
}

Category ReadCategory(const char* section, int key, int sprite, int colour, int scalePercent)
{
    return { ReadInt(section, "ToggleKey", key), ReadInt(section, "VisibleAtStart", 1) != 0, false,
             ReadInt(section, "Sprite", sprite), ReadInt(section, "Colour", colour),
             ReadInt(section, "ScalePercent", scalePercent) / 100.0f };
}

void LoadSettings()
{
    g_settings.shortRange = ReadInt("Main", "ShortRange", 1) != 0;
    g_settings.birds = ReadCategory("Birds", VK_F10, 4, 13, 35);
    g_settings.jumps = ReadCategory("StuntJumps", VK_F9, 79, 0, 40);
}

// ---------------------------------------------------------------- pattern search

// Finds every place in the executable's code that matches, "?" being any byte.
std::vector<uint8_t*> FindPattern(const char* pattern)
{
    std::vector<int> bytes;
    for (const char* p = pattern; *p;)
    {
        if (*p == ' ') { ++p; continue; }
        if (*p == '?') { bytes.push_back(-1); ++p; continue; }
        char* end;
        bytes.push_back(static_cast<int>(strtoul(p, &end, 16)));
        p = end;
    }

    auto base = reinterpret_cast<uint8_t*>(GetModuleHandleA(nullptr));
    auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    auto text = IMAGE_FIRST_SECTION(nt);
    uint8_t* begin = base + text->VirtualAddress;
    uint8_t* last = begin + text->Misc.VirtualSize - bytes.size();

    std::vector<uint8_t*> found;
    for (uint8_t* at = begin; at <= last; ++at)
    {
        size_t i = 0;
        while (i < bytes.size() && (bytes[i] < 0 || at[i] == bytes[i]))
            ++i;
        if (i == bytes.size())
            found.push_back(at);
    }
    return found;
}

void PatchPointer(void* where, uint32_t value)
{
    DWORD old;
    VirtualProtect(where, 4, PAGE_EXECUTE_READWRITE, &old);
    memcpy(where, &value, 4);
    VirtualProtect(where, 4, old, &old);
    FlushInstructionCache(GetCurrentProcess(), where, 4);
}

// ---------------------------------------------------------------- script natives

struct NativeContext
{
    void* result;
    uint32_t argCount;
    void* args;
    uint32_t vectorCount;
    void* vectors[4];
    float vectorData[16];
};

using NativeHandler = void(__cdecl*)(NativeContext*);
using FindNative = NativeHandler(__stdcall*)(uint32_t hash);

FindNative g_findNative; // null in the old versions, whose handlers never move and are found once

struct OldNative
{
    uint32_t hash;
    const char* name; // 1.0.4.0 registers its natives by name, the later ones by hash
    NativeHandler handler;
} g_oldNatives[] = {
    { 0x62E319C6, "GET_PLAYER_ID" },
    { 0x08274BA4, "IS_PLAYER_PLAYING" },
    { 0x6E2B38F3, "IS_NETWORK_SESSION" },
    { 0x7D7619D2, "GET_CURRENT_EPISODE" },
    { 0x75DC4737, "IS_ANY_PICKUP_AT_COORDS" },
    { 0x7BBF3625, "REMOVE_BLIP" },
    { 0x0CA539D6, "PRINT_STRING_WITH_LITERAL_STRING_NOW" },
    { 0x3E7D3074, "ADD_BLIP_FOR_COORD" },
    { 0x6A90123D, "CHANGE_BLIP_SPRITE" },
    { 0x1D8800E3, "CHANGE_BLIP_COLOUR" },
    { 0x44D349D9, "CHANGE_BLIP_SCALE" },
    { 0x2ED90276, "SET_BLIP_AS_SHORT_RANGE" },
    { 0x6C9F2330, "CHANGE_BLIP_NAME_FROM_ASCII" },
};

NativeHandler FindOldNative(uint32_t hash)
{
    for (const OldNative& native : g_oldNatives)
        if (native.hash == hash)
            return native.handler;
    return nullptr;
}

uint32_t ToArg(float v) { uint32_t r; memcpy(&r, &v, 4); return r; }
uint32_t ToArg(int v) { return static_cast<uint32_t>(v); }
uint32_t ToArg(uint32_t v) { return v; }
uint32_t ToArg(const void* v) { return reinterpret_cast<uint32_t>(v); }

template <uint32_t Hash, typename... Args>
uint32_t Native(Args... args)
{
    // The game renews its native table at times, so the handler is looked up on every call.
    NativeHandler handler = g_findNative ? g_findNative(Hash) : FindOldNative(Hash);
    if (!handler)
        return 0;
    uint32_t stack[16] = { ToArg(args)... };
    NativeContext context = {};
    context.result = stack;
    context.args = stack;
    context.argCount = sizeof...(Args);
    handler(&context);
    return stack[0];
}

uint32_t GetPlayerId() { return Native<0x62E319C6>(); }
bool IsPlayerPlaying(uint32_t player) { return (Native<0x08274BA4>(player) & 0xFF) != 0; }
bool IsNetworkSession() { return (Native<0x6E2B38F3>() & 0xFF) != 0; }
uint32_t GetCurrentEpisode() { return Native<0x7D7619D2>(); }
bool IsAnyPickupAt(const Position& p) { return (Native<0x75DC4737>(p.x, p.y, p.z) & 0xFF) != 0; }
void RemoveBlip(uint32_t blip) { Native<0x7BBF3625>(blip); }
void ShowMessage(const char* text) { Native<0x0CA539D6>((const void*)"STRING", (const void*)text, 3000, 1); }

// The game lists what its scripts create: people, cars, objects, blips. There is room for 256 in all, and what does not
// fit is dropped without an error: it is never unfrozen once the ground under it has loaded, nor removed when its mission
// ends. The markers alone would nearly fill the list, so each one is taken out of it as soon as it is created.
struct ScriptResource
{
    uint8_t type; // 0: free
    uint32_t id;
    uint32_t script;
    uint32_t other[8];
};
static_assert(sizeof(ScriptResource) == 0x2C);

constexpr int kMaxScriptResources = 256;
constexpr uint8_t kBlipResource = 0x12;

uint8_t** g_scriptResources; // the game's list, after a 4-byte header

ScriptResource* GetScriptResources()
{
    return *g_scriptResources ? reinterpret_cast<ScriptResource*>(*g_scriptResources + 4) : nullptr;
}

void ReleaseBlipResource(uint32_t blip)
{
    ScriptResource* list = GetScriptResources();
    for (int i = 0; list && i < kMaxScriptResources; ++i)
        if (list[i].type == kBlipResource && list[i].id == blip)
            list[i] = { 0, 0xFFFFFFFF };
}

int CountScriptResources()
{
    ScriptResource* list = GetScriptResources();
    int used = 0;
    for (int i = 0; list && i < kMaxScriptResources; ++i)
        used += list[i].type != 0;
    return used;
}

uint32_t AddBlip(const Position& p, const char* name, const Category& style)
{
    uint32_t blip = 0;
    Native<0x3E7D3074>(p.x, p.y, p.z, (const void*)&blip); // ADD_BLIP_FOR_COORD
    if (!blip)
        return 0;
    ReleaseBlipResource(blip);
    Native<0x6A90123D>(blip, style.sprite);             // CHANGE_BLIP_SPRITE
    Native<0x1D8800E3>(blip, style.colour);             // CHANGE_BLIP_COLOUR
    Native<0x44D349D9>(blip, style.scale);              // CHANGE_BLIP_SCALE
    Native<0x2ED90276>(blip, g_settings.shortRange ? 1 : 0); // SET_BLIP_AS_SHORT_RANGE
    Native<0x6C9F2330>(blip, (const void*)name);        // CHANGE_BLIP_NAME_FROM_ASCII
    return blip;
}

// ---------------------------------------------------------------- game data

constexpr uint32_t kMaxBlips = 1500;
constexpr size_t kBlipPosition = 0x30;
constexpr size_t kBlipType = 0x48;

uint8_t** g_blips; // the game's array of blips

struct StuntJump
{
    float startMin[4];
    float startMax[4];
    uint8_t other[0x34];
    uint8_t completed; // 54
    uint8_t found;
    uint8_t pad[0xA];
};
static_assert(sizeof(StuntJump) == 0x60 && offsetof(StuntJump, completed) == 0x54);

struct StuntJumpPool
{
    StuntJump* items;
    uint8_t* flags; // 0x80: the slot is free
    uint32_t size;
    uint32_t itemSize;
};

StuntJumpPool** g_stuntJumps;

// ---------------------------------------------------------------- markers

enum Episode { EpisodeIV = 0, EpisodeTLAD = 1, EpisodeTBoGT = 2 };

struct Marker
{
    Position position;
    int jump;      // slot in the stunt jump pool, or -1 for a bird
    bool left;     // still to be collected
    uint32_t blip; // 0 when not on the map
};

std::vector<Marker> g_markers;
int g_episode = -1;
size_t g_next;         // next marker to check
bool g_checkedAll;     // every marker was checked at least once

const char* BirdName() { return g_episode == EpisodeIV ? "Pigeon" : "Seagull"; }

// The game's blip for this marker. Null if the game has dropped it, as it does when a save is loaded:
// its number may then belong to a blip of the game, which must not be touched.
uint8_t* FindBlip(const Marker& marker)
{
    uint32_t slot = marker.blip & 0xFFFF;
    if (!marker.blip || slot >= kMaxBlips)
        return nullptr;
    uint8_t* blip = g_blips[slot];
    if (!blip || *reinterpret_cast<uint16_t*>(blip) != marker.blip >> 16)
        return nullptr;
    auto at = reinterpret_cast<const float*>(blip + kBlipPosition);
    return at[0] == marker.position.x && at[1] == marker.position.y ? blip : nullptr;
}

const StuntJump* FindJump(int slot)
{
    StuntJumpPool* pool = *g_stuntJumps;
    if (!pool || pool->itemSize != sizeof(StuntJump) || static_cast<uint32_t>(slot) >= pool->size || (pool->flags[slot] & 0x80))
        return nullptr;
    return &pool->items[slot];
}

void ClearMarkers()
{
    for (Marker& marker : g_markers)
        if (FindBlip(marker))
            RemoveBlip(marker.blip);
    g_markers.clear();
    g_next = 0;
    g_checkedAll = false;
}

void BuildMarkers(int episode)
{
    ClearMarkers();
    g_episode = episode;

    auto addBirds = [](const auto& positions) {
        for (const Position& position : positions)
            g_markers.push_back({ position, -1, false, 0 });
    };
    if (episode == EpisodeTLAD) addBirds(kSeagullsTLAD);
    else if (episode == EpisodeTBoGT) addBirds(kSeagullsTBoGT);
    else addBirds(kPigeons);
    for (int slot = 0; slot < 64; ++slot)
        g_markers.push_back({ {}, slot, false, 0 });
    Log("Episode %d: %zu places to check", episode, g_markers.size());
}

void UpdateMarker(Marker& marker)
{
    if (marker.jump < 0)
    {
        marker.left = IsAnyPickupAt(marker.position);
    }
    else
    {
        const StuntJump* jump = FindJump(marker.jump);
        marker.left = jump && !jump->completed;
        if (marker.left && !marker.blip)
            marker.position = { (jump->startMin[0] + jump->startMax[0]) / 2, (jump->startMin[1] + jump->startMax[1]) / 2,
                                (jump->startMin[2] + jump->startMax[2]) / 2 };
    }

    bool onMap = FindBlip(marker) != nullptr;
    const Category& category = marker.jump < 0 ? g_settings.birds : g_settings.jumps;
    bool wanted = category.visible && marker.left;
    if (onMap && !wanted)
        RemoveBlip(marker.blip);
    if (!wanted)
        marker.blip = 0;
    else if (!onMap)
        marker.blip = AddBlip(marker.position, marker.jump < 0 ? BirdName() : "Stunt Jump", category);
}

void CountLeft(int& birds, int& jumps)
{
    birds = jumps = 0;
    for (const Marker& marker : g_markers)
        if (marker.left)
            ++(marker.jump < 0 ? birds : jumps);
}

void Toggle(Category& category)
{
    category.visible = !category.visible;
    for (Marker& marker : g_markers)
        UpdateMarker(marker);

    int birds, jumps;
    CountLeft(birds, jumps);
    bool isBirds = &category == &g_settings.birds;
    static char text[64]; // the game may keep the pointer
    if (category.visible)
        snprintf(text, sizeof(text), "%ss on: %d left", isBirds ? BirdName() : "Stunt Jump", isBirds ? birds : jumps);
    else
        snprintf(text, sizeof(text), "%ss off", isBirds ? BirdName() : "Stunt Jump");
    ShowMessage(text);
    Log("%s", text);
}

bool TogglePressed(Category& category)
{
    DWORD process = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &process);
    bool down = category.toggleKey && process == GetCurrentProcessId() && (GetAsyncKeyState(category.toggleKey) & 0x8000) != 0;
    bool pressed = down && !category.keyDown;
    category.keyDown = down;
    return pressed;
}

void Update()
{
    bool birdsPressed = TogglePressed(g_settings.birds);
    bool jumpsPressed = TogglePressed(g_settings.jumps);
    if (!IsPlayerPlaying(GetPlayerId()))
        return;
    if (IsNetworkSession())
    {
        ClearMarkers();
        g_episode = -1;
        return;
    }

    int episode = static_cast<int>(GetCurrentEpisode());
    if (episode != g_episode)
        BuildMarkers(episode);
    if (birdsPressed)
        Toggle(g_settings.birds);
    if (jumpsPressed)
        Toggle(g_settings.jumps);

    // A few per frame: each one is checked several times a second at no visible cost.
    for (int i = 0; i < 12 && !g_markers.empty(); ++i)
    {
        UpdateMarker(g_markers[g_next]);
        if (++g_next < g_markers.size())
            continue;
        g_next = 0;
        if (!g_checkedAll)
        {
            g_checkedAll = true;
            int birds, jumps;
            CountLeft(birds, jumps);
            Log("First check done: %d birds and %d stunt jumps left. Script list: %d of %d used", birds, jumps,
                CountScriptResources(), kMaxScriptResources);
        }
    }
}

// ---------------------------------------------------------------- hooks

using GameProcess = void(__cdecl*)();
using SaveBlock = bool(__cdecl*)();

GameProcess g_gameProcess;
SaveBlock g_saveRadar;
SaveBlock g_loadRadar;

void __cdecl OnGameProcess()
{
    Update();
    g_gameProcess();
}

// The game writes blips into the save, but only 150 of them. Ours must stay out: they would push out
// the game's own and would remain in the save without this plugin. Blips with no type are skipped.
bool __cdecl OnSaveRadar()
{
    std::vector<std::pair<uint32_t*, uint32_t>> hidden;
    for (const Marker& marker : g_markers)
        if (uint8_t* blip = FindBlip(marker))
        {
            auto type = reinterpret_cast<uint32_t*>(blip + kBlipType);
            hidden.push_back({ type, *type });
            *type = 0;
        }
    bool result = g_saveRadar();
    for (auto& [type, value] : hidden)
        *type = value;
    Log("Saving: kept %zu markers out of the save. Script list: %d of %d used", hidden.size(), CountScriptResources(),
        kMaxScriptResources);
    return result;
}

// Loading drops every blip.
bool __cdecl OnLoadRadar()
{
    for (Marker& marker : g_markers)
        marker.blip = 0;
    g_checkedAll = false;
    g_next = 0;
    return g_loadRadar();
}

// Reads the old versions' handlers from the code that registers them: push handler; push hash or name; call Register.
size_t FindOldNatives(uint8_t* base, size_t imageSize)
{
    size_t found = 0;
    for (uint8_t* at : FindPattern("68 ? ? ? ? 68 ? ? ? ? E8"))
    {
        auto handler = *reinterpret_cast<uint8_t**>(at + 1);
        auto id = *reinterpret_cast<uint32_t*>(at + 6);
        auto name = reinterpret_cast<const char*>(id);
        bool isPointer = id >= reinterpret_cast<uintptr_t>(base) && id < reinterpret_cast<uintptr_t>(base) + imageSize - 64;
        if (handler < base || handler >= base + imageSize)
            continue;
        for (OldNative& native : g_oldNatives)
            if (!native.handler && (id == native.hash || (isPointer && strcmp(name, native.name) == 0)))
            {
                native.handler = reinterpret_cast<NativeHandler>(handler);
                ++found;
            }
    }
    return found;
}

bool Install()
{
    // Everything is found before anything is changed, so an unknown game version is left as it is.
    auto native = FindPattern("56 8B 35 ? ? ? ? 85 F6 75 06 33 C0 5E C2 04 00");
    auto blips = FindPattern("8B 4C 24 04 83 F9 FF 74 ? 0F B7 C1 3D DB 05 00 00 77 ? 8B 14 85");
    auto jumps = FindPattern("8B 0D ? ? ? ? 83 EC 10 E8 ? ? ? ? 8B D0 85 D2 75 ? 83 C8 FF 8B E5 5D C3");
    auto process = FindPattern("E8 ? ? ? ? E8 ? ? ? ? E8 ? ? ? ? B9 ? ? ? ? E8 ? ? ? ? E8 ? ? ? ? E8 ? ? ? ? E8 ? ? ? ? B9");

    // In each function that adds a blip: mov esi, list; ...; push 12h; push [edi]; mov ecx, esi; call Register
    auto resources = FindPattern("8B 35 ? ? ? ? 6A 00 6A 00 E8 ? ? ? ? 50 6A 12 FF 37 8B CE E8");
    int blipsAt = 22, jumpsAt = 2;
    size_t oldNatives = 0;
    bool isOld = native.empty();
    if (isOld)
    {
        blips = FindPattern("8B 04 B5 ? ? ? ? 85 C0 0F 84 ? ? ? ? 8B 40 04 8B 0D ? ? ? ? 50 6A 12 E8");
        jumps = FindPattern("A1 ? ? ? ? 8B 48 08 8D 54 24 34 6A 04 52 89 4C 24 3C E8");
        resources = FindPattern("8B 3D ? ? ? ? 6A 00 6A 00 E8 ? ? ? ? 8B 0E 50 6A 12 51 8B CF E8");
        blipsAt = 3, jumpsAt = 1;
    }
    bool oneList = !resources.empty();
    for (uint8_t* at : resources)
        oneList = oneList && memcmp(at + 2, resources[0] + 2, 4) == 0;

    std::vector<uint8_t*> radar; // push save; push load; push "Radar"; mov ecx, ...; call RegisterSaveBlock
    auto base = reinterpret_cast<uint8_t*>(GetModuleHandleA(nullptr));
    auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + reinterpret_cast<IMAGE_DOS_HEADER*>(base)->e_lfanew);
    for (uint8_t* at : FindPattern("68 ? ? ? ? 68 ? ? ? ? 68 ? ? ? ? B9 ? ? ? ? E8"))
    {
        auto name = *reinterpret_cast<uint8_t**>(at + 11);
        if (name >= base && name < base + nt->OptionalHeader.SizeOfImage - 6 && memcmp(name, "Radar", 6) == 0)
            radar.push_back(at);
    }
    if (isOld)
        oldNatives = FindOldNatives(base, nt->OptionalHeader.SizeOfImage);

    Log("Found: natives %zu/%zu, blips %zu, stunt jumps %zu, game process %zu, radar save %zu, script list %zu", native.size(),
        oldNatives, blips.size(), jumps.size(), process.size(), radar.size(), resources.size());
    if ((isOld ? oldNatives != std::size(g_oldNatives) : native.size() != 2) || blips.size() != 1 || jumps.size() != 1 || process.size() != 1 || radar.size() != 1 ||
        !oneList)
        return false;

    if (!isOld)
        g_findNative = reinterpret_cast<FindNative>(native[1]);
    g_blips = *reinterpret_cast<uint8_t***>(blips[0] + blipsAt);
    g_stuntJumps = *reinterpret_cast<StuntJumpPool***>(jumps[0] + jumpsAt);
    g_scriptResources = *reinterpret_cast<uint8_t***>(resources[0] + 2);

    g_saveRadar = *reinterpret_cast<SaveBlock*>(radar[0] + 1);
    g_loadRadar = *reinterpret_cast<SaveBlock*>(radar[0] + 6);
    PatchPointer(radar[0] + 1, reinterpret_cast<uint32_t>(&OnSaveRadar));
    PatchPointer(radar[0] + 6, reinterpret_cast<uint32_t>(&OnLoadRadar));

    // The call may already lead to another plugin: it is kept and called after ours.
    uint8_t* call = process[0];
    g_gameProcess = reinterpret_cast<GameProcess>(call + 5 + *reinterpret_cast<int32_t*>(call + 1));
    PatchPointer(call + 1, reinterpret_cast<uint32_t>(&OnGameProcess) - reinterpret_cast<uint32_t>(call + 5));
    return true;
}

} // namespace

BOOL WINAPI DllMain(HINSTANCE module, DWORD reason, void*)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(module);
        char path[MAX_PATH] = {};
        GetModuleFileNameA(module, path, MAX_PATH);
        g_basePath = path;
        g_basePath.resize(g_basePath.find_last_of('.'));

        LoadSettings();
        Log(Install() ? "Ready" : "This game version is not supported: the plugin stays off");
    }
    return TRUE;
}
