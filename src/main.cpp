// Mina the Hollower Ultrawide Fix - ASI plugin
// Port of the Cheat Engine table in cave/. The patched code ("cave") is assembled from the table
// at build time (tools/ce2gas.py + tools/genhdr.py); this file finds the game addresses,
// places the cave next to the game, links it and installs the jumps.
#include <windows.h>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>
#include <string>
#include "cave_gen.h"

#define FIX_NAME "MinaUltrawideFix"
#define FIX_VERSION "1.1.0"

static HMODULE gSelf;
static FILE* gLog;

static void Log(const char* fmt, ...)
{
    if (!gLog) return;
    va_list a; va_start(a, fmt); vfprintf(gLog, fmt, a); va_end(a);
    fputc('\n', gLog); fflush(gLog);
}

struct Config {
    int enabled = 1;
    int superUltrawide = 0;
    int widthOverride = 0;
    int maxWidth = 400;
    int spannedHud = 0;
    int fullWidthBar = 1;
    int barHeight = 16;
    int fitRoom = 1;
    int cutscenes169 = 1;
    int tallScreens = 1;
    int verticalClip = 1;
} cfg;

static std::string Dir()
{
    char p[MAX_PATH]{};
    GetModuleFileNameA(gSelf, p, MAX_PATH);
    std::string s(p);
    return s.substr(0, s.find_last_of("\\/") + 1);
}

static void ReadConfig(const std::string& ini)
{
    auto get = [&](const char* sec, const char* key, int def) {
        return (int)GetPrivateProfileIntA(sec, key, def, ini.c_str());
    };
    cfg.enabled        = get("General", "Enabled", 1);
    cfg.superUltrawide = get("General", "SuperUltrawide", 0);
    cfg.widthOverride  = get("General", "WidthOverride", 0);
    cfg.spannedHud     = get("HUD", "SpannedHUD", 0);
    cfg.fullWidthBar   = get("HUD", "FullWidthHUDBar", 1);
    cfg.barHeight      = get("HUD", "HUDBarHeight", 16);
    cfg.fitRoom        = get("View", "FitRoomWidth", 1);
    cfg.cutscenes169   = get("View", "CutscenesIn16x9", 1);
    cfg.tallScreens    = get("View", "TallScreens", 1);
    cfg.verticalClip   = get("View", "VerticalClip", 1);
    if (cfg.widthOverride) {
        cfg.widthOverride &= ~1;
        if (cfg.widthOverride < 256) cfg.widthOverride = 256;
    }
    if (cfg.barHeight < 0) cfg.barHeight = 0;
    if (cfg.barHeight > 40) cfg.barHeight = 40;
}

// ---------- module / pattern helpers ----------
static uint8_t* gBase;
static uint8_t* gText;
static size_t gTextSize;

static bool InitModule()
{
    gBase = (uint8_t*)GetModuleHandleA(nullptr);
    auto dos = (IMAGE_DOS_HEADER*)gBase;
    auto nt = (IMAGE_NT_HEADERS64*)(gBase + dos->e_lfanew);
    auto sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++, sec++) {
        if (!memcmp(sec->Name, ".text", 5)) {
            gText = gBase + sec->VirtualAddress;
            gTextSize = sec->Misc.VirtualSize;
            return true;
        }
    }
    return false;
}

static std::vector<uint8_t*> Scan(const char* aob)
{
    std::vector<int> pat;
    for (const char* p = aob; *p;) {
        if (*p == ' ') { p++; continue; }
        if (p[0] == '?') { pat.push_back(-1); p += (p[1] == '?') ? 2 : 1; continue; }
        pat.push_back((int)strtoul(std::string(p, 2).c_str(), nullptr, 16));
        p += 2;
    }
    std::vector<uint8_t*> hits;
    size_t n = pat.size();
    for (size_t i = 0; i + n <= gTextSize; i++) {
        size_t j = 0;
        for (; j < n; j++)
            if (pat[j] >= 0 && gText[i + j] != pat[j]) break;
        if (j == n) hits.push_back(gText + i);
    }
    return hits;
}

static uint8_t* RipTarget(uint8_t* insnEnd, uint8_t* dispAt)
{
    return insnEnd + *(int32_t*)dispAt;
}

static uint8_t* AllocNear(uint8_t* base, size_t size)
{
    SYSTEM_INFO si; GetSystemInfo(&si);
    const uintptr_t gran = si.dwAllocationGranularity;
    const uintptr_t lo = (uintptr_t)base > 0x70000000 ? (uintptr_t)base - 0x70000000 : 0x10000;
    const uintptr_t hi = (uintptr_t)base + 0x70000000;
    // search upward from the image, then downward
    for (int pass = 0; pass < 2; pass++) {
        uintptr_t a = pass == 0 ? ((uintptr_t)base & ~(gran - 1)) : ((uintptr_t)base & ~(gran - 1)) - gran;
        while (a > lo && a < hi) {
            MEMORY_BASIC_INFORMATION mbi{};
            if (!VirtualQuery((void*)a, &mbi, sizeof(mbi))) break;
            if (mbi.State == MEM_FREE) {
                if (void* p = VirtualAlloc((void*)a, size, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE))
                    return (uint8_t*)p;
            }
            if (pass == 0) a = ((uintptr_t)mbi.BaseAddress + mbi.RegionSize + gran - 1) & ~(gran - 1);
            else a = ((uintptr_t)mbi.AllocationBase ? (uintptr_t)mbi.AllocationBase : a) - gran;
        }
    }
    return nullptr;
}


static void WriteCode(uint8_t* at, const uint8_t* bytes, size_t n)
{
    DWORD old;
    VirtualProtect(at, n, PAGE_EXECUTE_READWRITE, &old);
    memcpy(at, bytes, n);
    VirtualProtect(at, n, old, &old);
    FlushInstructionCache(GetCurrentProcess(), at, n);
}

static void JmpPatch(uint8_t* site, uint8_t* target, int len)
{
    uint8_t b[16];
    b[0] = 0xE9;
    *(int32_t*)(b + 1) = (int32_t)(target - (site + 5));
    for (int i = 5; i < len; i++) b[i] = 0x90;
    WriteCode(site, b, len);
}

// ---------- install ----------
static uint8_t* Find(const char* name)
{
    for (auto& p : pat::kPats) {
        if (strcmp(p.name, name)) continue;
        auto hits = Scan(p.aob);
        if (hits.size() != 1) {
            Log("Pattern '%s' found %d times (need exactly 1).", name, (int)hits.size());
            return nullptr;
        }
        return hits[0] + p.off;
    }
    Log("No pattern named '%s'.", name);
    return nullptr;
}

static int PatLen(const char* name)
{
    for (auto& p : pat::kPats)
        if (!strcmp(p.name, name)) return p.len;
    return 0;
}

static bool Install()
{
    if (!InitModule()) { Log("Couldn't read the game's code section."); return false; }

    const char* need[] = { "chk","mk","scl","cam","hud","clamp","clip","hb",
                           "nb0","nb1","nb2","nb3","nb4","nb5","mw0","mw1","mw2","mw3","mw4","mw5",
                           "clampH","camY","dmul",
                           "refUI","refHudCam","refRectVt","refWorldCam" };
    struct Site { const char* name; uint8_t* at; };
    std::vector<Site> s;
    for (auto n : need) {
        uint8_t* a = Find(n);
        if (!a) return false;
        s.push_back({ n, a });
    }
    auto at = [&](const char* n) -> uint8_t* {
        for (auto& x : s) if (!strcmp(x.name, n)) return x.at;
        return nullptr;
    };

    // globals, read out of the instructions that use them
    uint8_t* clamp = at("clamp");
    uint8_t* gWidth = RipTarget(clamp + 6, clamp + 2);           // virtual width (0x101A40C on GOG)
    uint8_t* scl = at("scl");
    if (memcmp(scl - 11, "\xF3\x0F\x10\x0D", 4)) { Log("Unexpected code before the scale site."); return false; }
    uint8_t* gUnit = RipTarget(scl - 3, scl - 7);                // 0.1 units per pixel
    uint8_t* g256 = RipTarget(scl + 8, scl + 4);                 // constant 256.0
    uint8_t* clip = at("clip");
    if (clip[-0x3D] != 0xE8) { Log("Unexpected code before the clip site."); return false; }
    uint8_t* fnAlloc = RipTarget(clip - 0x38, clip - 0x3C);      // command allocator
    uint8_t* gUI = RipTarget(at("refUI") + 7, at("refUI") + 3);
    uint8_t* gHudCam = RipTarget(at("refHudCam") + 7, at("refHudCam") + 3);
    uint8_t* gRectVt = RipTarget(at("refRectVt") + 7, at("refRectVt") + 3);
    uint8_t* gWorldCam = RipTarget(at("refWorldCam") + 7, at("refWorldCam") + 3);
    if (*(float*)g256 != 256.0f) { Log("Width constant isn't 256."); return false; }

    // tall screens: virtual height, read by the camera clamp next to the width one
    uint8_t* clampH = at("clampH");
    uint8_t* gHeight = RipTarget(clampH + 6, clampH + 2);        // virtual height (0x101A400 on GOG)
    if (gHeight != gWidth - 0xC) { Log("Height global isn't next to the width."); return false; }
    uint8_t* dmul = at("dmul");                                   // mulss xmm0,[144.0] in the draw area setup
    if (memcmp(dmul - 8, "\xF3\x0F\x10\x05", 4) || RipTarget(dmul, dmul - 4) != gUnit ||
        *(float*)RipTarget(dmul + 8, dmul + 4) != 144.0f) {
        Log("Unexpected code at the draw area site."); return false;
    }

    // the eight other readers of the virtual width: mov eax/ecx,[width]
    std::vector<uint8_t*> wsEax, wsEcx;
    for (size_t i = 0; i + 6 <= gTextSize; i++) {
        uint8_t* p = gText + i;
        if (p[0] != 0x8B || (p[1] != 0x05 && p[1] != 0x0D)) continue;
        if (RipTarget(p + 6, p + 2) != gWidth || p == clamp) continue;
        (p[1] == 0x05 ? wsEax : wsEcx).push_back(p);
    }
    if (wsEax.size() != 7 || wsEcx.size() != 1) {
        Log("Found %d/%d width readers (expected 7/1).", (int)wsEax.size(), (int)wsEcx.size());
        return false;
    }
    // the nine other readers of the virtual height: mov eax/ecx,[height]
    std::vector<uint8_t*> hsEax, hsEcx;
    for (size_t i = 0; i + 6 <= gTextSize; i++) {
        uint8_t* p = gText + i;
        if (p[0] != 0x8B || (p[1] != 0x05 && p[1] != 0x0D)) continue;
        if (RipTarget(p + 6, p + 2) != gHeight || p == clampH) continue;
        (p[1] == 0x05 ? hsEax : hsEcx).push_back(p);
    }
    if (hsEax.size() != 8 || hsEcx.size() != 1) {
        Log("Found %d/%d height readers (expected 8/1).", (int)hsEax.size(), (int)hsEcx.size());
        return false;
    }
    // HUD layout multiplies must read the 256 constant
    for (int i = 0; i < 6; i++) {
        char n[8]; sprintf(n, "mw%d", i);
        int len = PatLen(n);
        if (RipTarget(at(n) + len, at(n) + len - 4) != g256) { Log("%s doesn't read 256.", n); return false; }
    }

    uint8_t* cv = AllocNear(gBase, 0x2000);
    if (!cv) { Log("Couldn't allocate memory near the game."); return false; }
    memcpy(cv, cave::kCode, sizeof(cave::kCode));

    uint8_t* ext[cave::X_COUNT]{};
    auto setExt = [&](const char* n, uint8_t* v) {
        for (int i = 0; i < cave::X_COUNT; i++)
            if (!strcmp(cave::kExtNames[i], n)) ext[i] = v;
    };
    setExt("EXE_101A40C", gWidth);
    setExt("EXE_101A3FC", gUnit);
    setExt("EXE_101A400", gHeight);
    setExt("EXE_108BC50", gWorldCam);
    setExt("EXE_9FA490", at("nb5"));
    setExt("EXE_A031E0", at("nb4"));
    setExt("EXE_5257100", gUI);
    setExt("EXE_EDD330", gRectVt);
    setExt("EXE_BASE", gBase);
    setExt("EXE_108BAB0", gHudCam);
    setExt("EXE_131480", fnAlloc);
    setExt("chkRet", at("chk") + 11);
    setExt("mkRet", at("mk") + 11);
    setExt("sclRet", scl + 8);
    setExt("camRet", at("cam") + 0x46);
    setExt("hudRet", at("hud") + 15);
    setExt("hbRet", at("hb") + 7);
    setExt("clampRet", clamp + 6);
    setExt("clipRet", clip + 0x34);
    for (int i = 0; i < 6; i++) {
        char n[8], r[8]; sprintf(n, "nb%d", i); sprintf(r, "nbRet%d", i);
        setExt(r, at(n) + PatLen(n));
    }
    uint8_t* wsSite[8];
    for (int i = 0, k = 0; i < 8; i++) wsSite[i] = (i == 6) ? wsEcx[0] : wsEax[k++];
    for (int i = 0; i < 8; i++) {
        char r[8]; sprintf(r, "wsr%d", i);
        setExt(r, wsSite[i] + 6);
    }
    // height readers in address order; the ecx one is the eighth (hs7)
    uint8_t* hsSite[9];
    for (int i = 0, k = 0; i < 9; i++) hsSite[i] = (i == 7) ? hsEcx[0] : hsEax[k++];
    if (!(hsSite[6] < hsSite[7] && hsSite[7] < hsSite[8])) { Log("Height readers out of order."); return false; }
    for (int i = 0; i < 9; i++) {
        char r[8]; sprintf(r, "hsr%d", i);
        setExt(r, hsSite[i] + 6);
    }
    setExt("clampHRet", clampH + 6);
    setExt("camYRet", at("camY") + 9);
    for (int i = 0; i < cave::X_COUNT; i++) {
        if (!ext[i]) { Log("Unresolved symbol %s.", cave::kExtNames[i]); return false; }
    }
    for (auto& r : cave::kRels) {
        uint8_t* place = cv + r.off;
        intptr_t v = ext[r.ext] + r.addend - place;
        if (v < INT32_MIN || v > INT32_MAX) { Log("Symbol %s out of reach.", cave::kExtNames[r.ext]); return false; }
        *(int32_t*)place = (int32_t)v;
    }

    // settings
    *(int32_t*)(cv + cave::s_maxw) = cfg.superUltrawide ? 0 : cfg.maxWidth;
    *(int32_t*)(cv + cave::s_basew) = cfg.widthOverride;
    *(int32_t*)(cv + cave::s_nativehud) = cfg.spannedHud ? 1 : 0;
    *(int32_t*)(cv + cave::s_stripclip) = cfg.fullWidthBar ? 1 : 0;
    *(int32_t*)(cv + cave::s_stripPx) = cfg.barHeight;
    *(int32_t*)(cv + cave::s_fitroom) = cfg.fitRoom ? 1 : 0;
    *(int32_t*)(cv + cave::s_automode) = cfg.cutscenes169 ? 1 : 0;
    *(int32_t*)(cv + cave::s_vOn) = cfg.tallScreens ? 1 : 0;
    *(int32_t*)(cv + cave::s_partC) = cfg.verticalClip ? 1 : 0;
    FlushInstructionCache(GetCurrentProcess(), cv, 0x2000);

    // jumps into the cave
    JmpPatch(at("chk"), cv + cave::s_chkCode, 11);
    JmpPatch(at("mk"), cv + cave::s_mkCode, 11);
    JmpPatch(scl, cv + cave::s_sclCode, 8);
    JmpPatch(at("cam"), cv + cave::s_camCode, 5);
    JmpPatch(clamp, cv + cave::s_clampCode, 6);
    JmpPatch(clip, cv + cave::s_clipCode, 9);
    JmpPatch(at("hb"), cv + cave::s_hbCode, 7);
    JmpPatch(at("hud"), cv + cave::s_hudCode, 15);
    const uint32_t wsCode[8] = { cave::s_ws0, cave::s_ws1, cave::s_ws2, cave::s_ws3,
                                 cave::s_ws4, cave::s_ws5, cave::s_ws6, cave::s_ws7 };
    for (int i = 0; i < 8; i++) JmpPatch(wsSite[i], cv + wsCode[i], 6);
    const uint32_t hsCode[9] = { cave::s_hs0, cave::s_hs1, cave::s_hs2, cave::s_hs3, cave::s_hs4,
                                 cave::s_hs5, cave::s_hs6, cave::s_hs7, cave::s_hs8 };
    for (int i = 0; i < 9; i++) JmpPatch(hsSite[i], cv + hsCode[i], 6);
    JmpPatch(clampH, cv + cave::s_clampHCode, 6);
    JmpPatch(at("camY"), cv + cave::s_camYCode, 9);
    {
        int32_t d = (int32_t)((cv + cave::s_autohF) - (dmul + 8));
        WriteCode(dmul + 4, (uint8_t*)&d, 4);
    }

    if (cfg.spannedHud) {
        const uint32_t nbCode[6] = { cave::s_nbEnt0, cave::s_nbEnt1, cave::s_nbEnt2,
                                     cave::s_nbEnt3, cave::s_nbEnt4, cave::s_nbEnt5 };
        for (int i = 0; i < 6; i++) {
            char n[8]; sprintf(n, "nb%d", i);
            JmpPatch(at(n), cv + nbCode[i], PatLen(n));
        }
        for (int i = 0; i < 6; i++) {
            char n[8]; sprintf(n, "mw%d", i);
            int len = PatLen(n);
            uint8_t* site = at(n);
            int32_t d = (int32_t)((cv + cave::s_hudWf) - (site + len));
            WriteCode(site + len - 4, (uint8_t*)&d, 4);
        }
    }
    Log("Installed. Game at %p, fix code at %p.", gBase, cv);
    return true;
}

static void Init()
{
    std::string dir = Dir();
    gLog = fopen((dir + FIX_NAME ".log").c_str(), "w");
    Log(FIX_NAME " v" FIX_VERSION);
    ReadConfig(dir + FIX_NAME ".ini");
    Log("Enabled=%d SuperUltrawide=%d WidthOverride=%d SpannedHUD=%d FullWidthHUDBar=%d HUDBarHeight=%d FitRoomWidth=%d CutscenesIn16x9=%d TallScreens=%d VerticalClip=%d",
        cfg.enabled, cfg.superUltrawide, cfg.widthOverride, cfg.spannedHud, cfg.fullWidthBar, cfg.barHeight, cfg.fitRoom, cfg.cutscenes169,
        cfg.tallScreens, cfg.verticalClip);
    if (!cfg.enabled) { Log("Disabled in the INI."); return; }
    if (!Install()) Log("Not installed: the game was left unchanged. This game version may not be supported.");
}

#ifdef PROXY_VERSION
bool LoadRealVersion();
#endif

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        gSelf = module;
        DisableThreadLibraryCalls(module);
#ifdef PROXY_VERSION
        if (!LoadRealVersion()) return FALSE;
#endif
        Init();
    }
    return TRUE;
}
