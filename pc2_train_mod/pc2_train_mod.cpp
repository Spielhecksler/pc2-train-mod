// PC2 / Fast Food Tycoon 2 — F8 batch upgrade + Speed 1-4

#define WIN32_LEAN_AND_MEAN
#include <stddef.h>
#include <windows.h>
#include <cstdint>
#include <stdio.h>
#include <string.h>

// ============================================================
// Speed-Hook (Tasten 1-4)
// ============================================================

static int g_speed = 1;

typedef DWORD(WINAPI* SleepFn)(DWORD);
typedef BOOL(WINAPI* QueryPerformanceCounterFn)(LARGE_INTEGER*);
typedef DWORD(WINAPI* TimeGetTimeFn)();
typedef DWORD(WINAPI* WaitForSingleObjectFn)(HANDLE, DWORD);
static SleepFn g_originalSleep = nullptr;
static QueryPerformanceCounterFn g_originalQpc = nullptr;
static TimeGetTimeFn g_originalTimeGetTime = nullptr;
static WaitForSingleObjectFn g_originalWaitForSingleObject = nullptr;
static LONGLONG g_qpcFreq = 0;

// Pro Thread: Sim misst QPC/timeGetTime oft als Paar — globale Fake-Uhr bricht Kalender bei
// Parallel-Threads (Render + Sim).
struct ThreadTimeTrack {
    LONGLONG qpcLastReal = 0;
    LONGLONG qpcFake = 0;
    bool qpcInit = false;
    DWORD tgtLastReal = 0;
    DWORD tgtFake = 0;
    bool tgtInit = false;
};
#ifdef __GNUC__
static __thread ThreadTimeTrack t_timeTrack;
#else
static __declspec(thread) ThreadTimeTrack t_timeTrack;
#endif

static void EnsureQpcFreq() {
    if (g_qpcFreq) return;
    LARGE_INTEGER f{};
    if (QueryPerformanceFrequency(&f) && f.QuadPart > 0) g_qpcFreq = f.QuadPart;
    else g_qpcFreq = 1000000;
}

static DWORD ScaleWaitMs(DWORD ms) {
    if (g_speed <= 1 || ms == 0 || ms == INFINITE) return ms;
    DWORD scaled = ms / (DWORD)g_speed;
    return scaled ? scaled : 1;
}

static void SetSimSpeed(int speed) {
    if (speed < 1) speed = 1;
    if (speed > 4) speed = 4;
    g_speed = speed;
}

// Bei Speed > 1 keine Vanilla-UI-Repaints (F9 nach F8 @ 4x crasht sonst).
static bool SpeedAllowsHeavyUiRefresh() { return g_speed <= 1; }

static volatile LONG g_modReady = 0;
static volatile LONG g_initDone = 0;
static volatile LONG g_pendingPersonnelUiRefresh = 0;
static volatile LONG g_pendingF8Batch = 0;
static volatile LONG g_pendingF9Toggle = 0;

static void GetBatchLogPath(char* out, size_t outChars);
static FILE* OpenBatchLog(const char* mode);

static void WriteModStatus(const char* msg) {
    char path[MAX_PATH];
    GetBatchLogPath(path, sizeof(path));
    size_t n = strlen(path);
    const char* suffix = "mod_status.txt";
    if (n < sizeof(path) && n >= strlen("batch_log.txt")) {
        strcpy(path + n - strlen("batch_log.txt"), suffix);
        FILE* f = fopen(path, "a");
        if (f) {
            fprintf(f, "%s\n", msg);
            fclose(f);
        }
    }
}

static void RefreshPersonnelUiForCurrentEmployee();
static void RunBatchUpgrade();
static void ToggleMenuPrices();
static void RequestPersonnelUiRefresh();

static void ProcessDeferredGameOps() {
    if (InterlockedExchange(&g_pendingF8Batch, 0) == 1) {
        RunBatchUpgrade();
        if (SpeedAllowsHeavyUiRefresh()) RequestPersonnelUiRefresh();
    }
    if (InterlockedExchange(&g_pendingF9Toggle, 0) == 1) ToggleMenuPrices();
    if (InterlockedExchange(&g_pendingPersonnelUiRefresh, 0) == 1)
        RefreshPersonnelUiForCurrentEmployee();
}

static DWORD WINAPI HookedSleep(DWORD ms) {
    ProcessDeferredGameOps();
    ms = ScaleWaitMs(ms);
    if (g_originalSleep) return g_originalSleep(ms);
    return ms;
}

static DWORD WINAPI HookedWaitForSingleObject(HANDLE handle, DWORD ms) {
    ProcessDeferredGameOps();
    ms = ScaleWaitMs(ms);
    if (g_originalWaitForSingleObject) return g_originalWaitForSingleObject(handle, ms);
    return WAIT_FAILED;
}

static BOOL WINAPI HookedQueryPerformanceCounter(LARGE_INTEGER* counter) {
    if (!g_originalQpc || !counter) return FALSE;
    BOOL ok = g_originalQpc(counter);
    if (!ok) return ok;

    EnsureQpcFreq();
    ThreadTimeTrack& tr = t_timeTrack;
    const LONGLONG real = counter->QuadPart;
    if (!tr.qpcInit) {
        tr.qpcInit = true;
        tr.qpcLastReal = real;
        tr.qpcFake = real;
        counter->QuadPart = real;
        return ok;
    }

    LONGLONG d = real - tr.qpcLastReal;
    if (d < 0) {
        tr.qpcLastReal = real;
        tr.qpcFake = real;
        counter->QuadPart = real;
        return ok;
    }

    const LONGLONG maxReal = g_qpcFreq / 20;
    if (d > maxReal) d = maxReal;

    tr.qpcLastReal = real;
    if (g_speed > 1) tr.qpcFake += d * g_speed;
    else tr.qpcFake += d;

    counter->QuadPart = tr.qpcFake;
    return ok;
}

static DWORD WINAPI HookedTimeGetTime() {
    if (!g_originalTimeGetTime) return 0;
    const DWORD real = g_originalTimeGetTime();
    ThreadTimeTrack& tr = t_timeTrack;
    if (!tr.tgtInit) {
        tr.tgtInit = true;
        tr.tgtLastReal = real;
        tr.tgtFake = real;
        return real;
    }

    DWORD d = real - tr.tgtLastReal;
    if ((int)d < 0) {
        tr.tgtLastReal = real;
        tr.tgtFake = real;
        return tr.tgtFake;
    }
    if (d > 100) d = 100;

    tr.tgtLastReal = real;
    if (g_speed > 1) tr.tgtFake += d * (DWORD)g_speed;
    else tr.tgtFake += d;

    return tr.tgtFake;
}

static bool HookOneIat(HMODULE hMain, const char* importDll, const char* funcName, void* hook,
                       void** original) {
    if (!hMain || !importDll || !funcName || !hook) return false;

    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(hMain);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>((BYTE*)hMain + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return false;

    IMAGE_DATA_DIRECTORY* iatDir = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (iatDir->Size == 0) return false;

    auto* imports =
        reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>((BYTE*)hMain + iatDir->VirtualAddress);

    for (int i = 0; imports[i].Name; i++) {
        const char* dllName = reinterpret_cast<const char*>((BYTE*)hMain + imports[i].Name);
        if (_stricmp(dllName, importDll) != 0) continue;

        auto* origThunk = reinterpret_cast<IMAGE_THUNK_DATA*>((BYTE*)hMain +
            (imports[i].OriginalFirstThunk ? imports[i].OriginalFirstThunk : imports[i].FirstThunk));
        auto* thunk =
            reinterpret_cast<IMAGE_THUNK_DATA*>((BYTE*)hMain + imports[i].FirstThunk);

        while (origThunk->u1.Ordinal) {
            const char* impName = nullptr;
            if (origThunk->u1.Ordinal & IMAGE_ORDINAL_FLAG32) {
                ++origThunk;
                ++thunk;
                continue;
            }
            const auto* ibn = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(
                (BYTE*)hMain + origThunk->u1.AddressOfData);
            impName = reinterpret_cast<const char*>(ibn->Name);

            if (_stricmp(impName, funcName) == 0) {
                if (original && !*original) *original = (void*)thunk->u1.Function;
                DWORD oldProt = 0;
                if (!VirtualProtect(&thunk->u1.Function, sizeof(void*), PAGE_READWRITE, &oldProt))
                    return false;
                thunk->u1.Function = reinterpret_cast<uintptr_t>(hook);
                VirtualProtect(&thunk->u1.Function, sizeof(void*), oldProt, &oldProt);
                return true;
            }
            ++origThunk;
            ++thunk;
        }
    }
    return false;
}

struct SpeedHookResult {
    bool sleep = false;
    bool qpc = false;
    bool tgt = false;
    bool wfso = false;
};


// ============================================================
// F8 Batch-Upgrade
// ============================================================

namespace addr {
constexpr uintptr_t kGamePtr = 0x0057C670;
constexpr uintptr_t kIdMapLookup = 0x004017F0;
constexpr uintptr_t kGameGetPlayerBySlot = 0x00488BE0;
constexpr uintptr_t kGameGetCostForType = 0x004D4330;
constexpr uintptr_t kGameCanAfford = 0x00477E40;
constexpr uintptr_t kRatingClampAdjusted = 0x004D3F90;
constexpr uintptr_t kRatingAdjustA = 0x004D3FC0;
constexpr uintptr_t kRatingAdjustB = 0x004D3FE0;
constexpr uintptr_t kCompanyPtr = 0x0057C6D0;
constexpr uintptr_t kCurrentBranchIdx = 0x00568728;
constexpr uintptr_t kCurrentStaffIdx = 0x0056872C;
constexpr uintptr_t kCharacterApplyTraining = 0x004D43A0;
constexpr uintptr_t kWindowUpdateStaffPlanPage = 0x00493110;
constexpr uintptr_t kBranchRefreshStaffUi = 0x004805D0;
constexpr uintptr_t kBranchMenuCategory = 0x0057C6A8;
constexpr uintptr_t kBranchComputeRecipePrice = 0x00513BF0;
// Verkaufspreis +/- (Gadget 0x1f42/0x1f44): cmp/mov mit 0x63 (=99) → 0x14 (=20)
constexpr uintptr_t kPatchSellCmpImm = 0x00496DA8;
constexpr uintptr_t kPatchSellMovImm = 0x00496DAC;
constexpr uintptr_t kPatchAiSellCmpImm = 0x004FF85A;
constexpr uintptr_t kCityBuildingListPageUpdate = 0x004962E0;
constexpr int kGameOffsetSubMenuPageWindow = 0x264;
constexpr int kLedgerTraining = 0x0B;
}

constexpr int kMenuPriceSellMax = 20;        // Verkaufspreis-Balken +0x14ac
constexpr int kMenuPriceIngredientMax = 500; // Zutaten-% +0x14a8
constexpr int kMenuPriceRestoreSell = 10;    // F9 Zurück (Spiel-Default)
constexpr int kMenuPriceRestoreIngredient = 100;

constexpr int kMaxSkillValue = 119;
constexpr int kMaxLevel = 5;

using IdMapLookupFn = void*(__thiscall*)(void* map, int key, int* outIndex);
using GameGetPlayerBySlotFn = void*(__thiscall*)(void* game, int slot);
using GameGetCostForTypeFn = int(__thiscall*)(void* character, unsigned upgradeType);
using GameCanAffordFn = unsigned(__thiscall*)(void* branch, int ledgerCat, float cost,
                                              char deductMoney, int statsFilter);
using CharacterApplyTrainingFn = void(__thiscall*)(void* character, unsigned trainingType);

static IdMapLookupFn IdMapLookup = reinterpret_cast<IdMapLookupFn>(addr::kIdMapLookup);
static GameGetPlayerBySlotFn GameGetPlayerBySlot =
    reinterpret_cast<GameGetPlayerBySlotFn>(addr::kGameGetPlayerBySlot);
static GameGetCostForTypeFn GameGetCostForType =
    reinterpret_cast<GameGetCostForTypeFn>(addr::kGameGetCostForType);
static GameCanAffordFn GameCanAfford = reinterpret_cast<GameCanAffordFn>(addr::kGameCanAfford);
static CharacterApplyTrainingFn CharacterApplyTraining =
    reinterpret_cast<CharacterApplyTrainingFn>(addr::kCharacterApplyTraining);

using BranchComputeRecipePriceFn = float(__thiscall*)(void* recipeCompany, int branch,
                                                     int pricePercentOrMinus999);

static BranchComputeRecipePriceFn BranchComputeRecipePrice =
    reinterpret_cast<BranchComputeRecipePriceFn>(addr::kBranchComputeRecipePrice);

using RatingClampAdjustedFn = int(__fastcall*)(void* character);
using RatingAdjustAFn = int(__fastcall*)(void* character);
using RatingAdjustBFn = int(__fastcall*)(void* character);

static RatingClampAdjustedFn RatingClampAdjusted =
    reinterpret_cast<RatingClampAdjustedFn>(addr::kRatingClampAdjusted);
static RatingAdjustAFn RatingAdjustA = reinterpret_cast<RatingAdjustAFn>(addr::kRatingAdjustA);
static RatingAdjustBFn RatingAdjustB = reinterpret_cast<RatingAdjustBFn>(addr::kRatingAdjustB);

// Vanilla PersonnelPlan: Sonder-UI nur bei +0x824 == 3 (Lieferbursch); 2 = Kellner.
constexpr int kProfessionDelivery = 3; // Lieferbursch; Kellner = 2
constexpr int kRatingUiMax = 99; // Vanilla UI block at > 99 (%)

static const char* ProfessionName(unsigned prof) {
    switch (prof) {
        case 0: return "Service";
        case 1: return "Koch";
        case 2: return "Kellner";
        case 3: return "Lieferbursch";
        default: return "unbekannt";
    }
}

static void GetBatchLogPath(char* out, size_t outChars) {
    if (!out || outChars < 2) return;
    out[0] = '\0';
    DWORD n = GetModuleFileNameA(nullptr, out, (DWORD)outChars);
    if (n == 0 || n >= outChars) {
        strncpy(out, "batch_log.txt", outChars - 1);
        out[outChars - 1] = '\0';
        return;
    }
    for (int i = (int)strlen(out) - 1; i >= 0; --i) {
        if (out[i] == '\\' || out[i] == '/') {
            out[i + 1] = '\0';
            break;
        }
    }
    size_t base = strlen(out);
    const char* suffix = "batch_log.txt";
    if (base + strlen(suffix) + 1 > outChars) return;
    strcat(out, suffix);
}

static FILE* OpenBatchLog(const char* mode) {
    char path[MAX_PATH];
    GetBatchLogPath(path, sizeof(path));
    return fopen(path, mode);
}

struct BranchResolve {
    void* game = nullptr;
    void* company = nullptr;
    int branchIdx = -1;
    void* branchMapBranch = nullptr;  // company+0x148, aktueller Filialindex
    void* gameUiBranch = nullptr;     // game+0x9c (Menü-/Gebäude-UI-Kontext)
    void* gameFocusPtr = nullptr;     // game+0x98
};

static bool ResolveBranchContext(BranchResolve* ctx, FILE* log) {
    if (!ctx) return false;
    *ctx = BranchResolve{};

    ctx->game = *reinterpret_cast<void**>(addr::kGamePtr);
    if (!ctx->game) {
        if (log) fprintf(log, "FAIL: game ptr is NULL\n");
        return false;
    }

    auto* g = reinterpret_cast<unsigned char*>(ctx->game);
    ctx->gameFocusPtr = *reinterpret_cast<void**>(g + 0x98);
    ctx->gameUiBranch = *reinterpret_cast<void**>(g + 0x9c);

    ctx->company = *reinterpret_cast<void**>(addr::kCompanyPtr);
    ctx->branchIdx = *reinterpret_cast<int*>(addr::kCurrentBranchIdx);
    if (ctx->company) {
        ctx->branchMapBranch = IdMapLookup(
            reinterpret_cast<void*>(reinterpret_cast<unsigned char*>(ctx->company) + 0x148),
            ctx->branchIdx, nullptr);
    } else if (log) {
        fprintf(log, "WARN: company is NULL (menu) — nutze game+0x9c\n");
    }

    if (!ctx->branchMapBranch && !ctx->gameUiBranch && log) {
        fprintf(log, "FAIL: no branch (idx=%d)\n", ctx->branchIdx);
    } else if (!ctx->branchMapBranch && log) {
        fprintf(log, "WARN: branch map miss (idx=%d), using game+0x9c\n", ctx->branchIdx);
    }
    return ctx->branchMapBranch != nullptr || ctx->gameUiBranch != nullptr;
}

static void PatchU8(uintptr_t addr, uint8_t value) {
    void* p = reinterpret_cast<void*>(addr);
    DWORD oldProt = 0;
    if (!VirtualProtect(p, 1, PAGE_EXECUTE_READWRITE, &oldProt)) return;
    *reinterpret_cast<uint8_t*>(p) = value;
    VirtualProtect(p, 1, oldProt, &oldProt);
}

static void ApplyVerkaufspreisExePatches() {
    const uint8_t imm20 = static_cast<uint8_t>(kMenuPriceSellMax);
    PatchU8(addr::kPatchSellCmpImm, imm20);
    PatchU8(addr::kPatchSellMovImm, imm20);
    PatchU8(addr::kPatchAiSellCmpImm, imm20);
}

static void* BranchForMenuOps(const BranchResolve& ctx) {
    if (ctx.gameUiBranch) return ctx.gameUiBranch;
    return ctx.branchMapBranch;
}

// F8 / Personal: Filiale aus company+0x148 (Vanilla); game+0x9c nur Fallback (Menü-UI).
static void* BranchForGameplay(const BranchResolve& ctx) {
    if (ctx.branchMapBranch) return ctx.branchMapBranch;
    return ctx.gameUiBranch;
}

static void InvalidateMenuRatings(unsigned char* branch) {
    *reinterpret_cast<int*>(branch + 0x1714) = 0;
}

static void* GetMenuPriceUiWindow() {
    void* game = *reinterpret_cast<void**>(addr::kGamePtr);
    if (!game || IsBadReadPtr(game, 0x26c)) return nullptr;
    auto* g = reinterpret_cast<unsigned char*>(game);
    void* window = *reinterpret_cast<void**>(g + addr::kGameOffsetSubMenuPageWindow);
    if (window && !IsBadReadPtr(window, 8)) return window;
    window = *reinterpret_cast<void**>(g + 0x268);
    if (window && !IsBadReadPtr(window, 8)) return window;
    return nullptr;
}

static bool IsPersonnelSubMenuPage(void* game) {
    if (!game || IsBadReadPtr(game, 0x29c)) return false;
    auto* g = reinterpret_cast<unsigned char*>(game);
    const int tab = *reinterpret_cast<int*>(g + 0x290);
    if (tab < 0 || tab > 16) return false;
    return *reinterpret_cast<int*>(g + tab * 4 + 0x298) == 2;
}

using WindowUpdateStaffPlanPageFn = void(__cdecl*)(void* window, char useSelectedBranch,
                                                   char playSound);
using BranchRefreshStaffUiFn = void(__fastcall*)(void* branch);

// Voller Personalplan wie Vanilla (-0x18693): Liste, Detail, Rating-Balken.
static void RefreshPersonnelUiForCurrentEmployee() {
    if (!SpeedAllowsHeavyUiRefresh()) return;
    void* game = *reinterpret_cast<void**>(addr::kGamePtr);
    if (!IsPersonnelSubMenuPage(game)) return;

    void* window = GetMenuPriceUiWindow();
    if (!window || IsBadReadPtr(window, 8)) return;

    BranchResolve ctx;
    if (ResolveBranchContext(&ctx, nullptr)) {
        void* branch = BranchForGameplay(ctx);
        if (branch && !IsBadReadPtr(branch, 0x1518))
            reinterpret_cast<BranchRefreshStaffUiFn>(addr::kBranchRefreshStaffUi)(branch);
    }

    if (!IsBadReadPtr(window, 0x100))
        reinterpret_cast<WindowUpdateStaffPlanPageFn>(addr::kWindowUpdateStaffPlanPage)(window, 0, 0);
}

static void RequestPersonnelUiRefresh() {
    InterlockedExchange(&g_pendingPersonnelUiRefresh, 1);
}

static void WriteBranchMenuPriceFields(unsigned char* branch, int ingredientPct, int sellOffset) {
    if (!branch || IsBadReadPtr(branch, 0x14b0)) return;
    *reinterpret_cast<int*>(branch + 0x14a8) = ingredientPct;
    *reinterpret_cast<int*>(branch + 0x14ac) = sellOffset;
    InvalidateMenuRatings(branch);
}

static void ApplyMenuPriceToAllBranchViews(const BranchResolve& ctx, int ingredientPct,
                                           int sellOffset) {
    if (ctx.gameUiBranch && !IsBadReadPtr(ctx.gameUiBranch, 0x14b0))
        WriteBranchMenuPriceFields(reinterpret_cast<unsigned char*>(ctx.gameUiBranch), ingredientPct,
                                    sellOffset);
    if (ctx.branchMapBranch && ctx.branchMapBranch != ctx.gameUiBranch &&
        !IsBadReadPtr(ctx.branchMapBranch, 0x14b0))
        WriteBranchMenuPriceFields(reinterpret_cast<unsigned char*>(ctx.branchMapBranch),
                                    ingredientPct, sellOffset);
}

static bool ClampBranchSellOffset(unsigned char* branch) {
    if (!branch || IsBadReadPtr(branch, 0x14b0)) return false;
    int* sell = reinterpret_cast<int*>(branch + 0x14ac);
    if (*sell > kMenuPriceSellMax) {
        *sell = kMenuPriceSellMax;
        InvalidateMenuRatings(branch);
        return true;
    }
    return false;
}

using CityBuildingListPageUpdateFn = void(__cdecl*)(void* window, char fullUiRebuild);

static bool RefreshMenuPriceUi(FILE* log) {
    void* window = GetMenuPriceUiWindow();
    if (!window) {
        if (log) fprintf(log, "UI refresh: kein Fenster (game+0x264 NULL)\n");
        return false;
    }
    auto update =
        reinterpret_cast<CityBuildingListPageUpdateFn>(addr::kCityBuildingListPageUpdate);
    update(window, 0);
    if (log) fprintf(log, "UI refresh: CityBuildingListPage_Update fenster=%p\n", window);
    return true;
}

static bool BranchMenuPriceIsMax(const unsigned char* branch) {
    if (!branch || IsBadReadPtr(const_cast<unsigned char*>(branch), 0x14b0)) return false;
    const int ing = *reinterpret_cast<const int*>(branch + 0x14a8);
    const int sell = *reinterpret_cast<const int*>(branch + 0x14ac);
    return ing == kMenuPriceIngredientMax && sell == kMenuPriceSellMax;
}

static void EnforceMenuPriceCapsOnce() {
    void* game = *reinterpret_cast<void**>(addr::kGamePtr);
    if (!game || IsBadReadPtr(game, 0xa0)) return;
    void* uiBranch = *reinterpret_cast<void**>(reinterpret_cast<unsigned char*>(game) + 0x9c);
    if (uiBranch && !IsBadReadPtr(uiBranch, 0x14b0))
        ClampBranchSellOffset(reinterpret_cast<unsigned char*>(uiBranch));
}

static void ToggleMenuPrices() {
    FILE* log = OpenBatchLog("w");
    if (!log) return;

    BranchResolve ctx;
    if (!ResolveBranchContext(&ctx, log)) {
        fprintf(log, "F9 FAIL: ResolveBranchContext\n");
        fclose(log);
        return;
    }

    void* branch = BranchForMenuOps(ctx);
    if (!branch || IsBadReadPtr(branch, 0x14b0)) {
        fprintf(log, "F9 FAIL: branch invalid (%p)\n", branch);
        fclose(log);
        return;
    }

    auto* br = reinterpret_cast<unsigned char*>(branch);
    int* ingredientPct = reinterpret_cast<int*>(br + 0x14a8);
    int* sellOffset = reinterpret_cast<int*>(br + 0x14ac);

    const bool atMax = BranchMenuPriceIsMax(br);

    fprintf(log, "=== F9 MENU PRICE TOGGLE ===\n");
    fprintf(log, "speed=%d\n", g_speed);
    fprintf(log, "branch=%p idx=%d vorher: zutaten=%d verkauf=%d (RAM max=%d)\n", branch,
            ctx.branchIdx, *ingredientPct, *sellOffset, atMax ? 1 : 0);

    int targetIng = 0;
    int targetSell = 0;
    if (atMax) {
        targetIng = kMenuPriceRestoreIngredient;
        targetSell = kMenuPriceRestoreSell;
        fprintf(log, "-> MIN: zutaten=%d verkauf=%d\n", targetIng, targetSell);
    } else {
        targetIng = kMenuPriceIngredientMax;
        targetSell = kMenuPriceSellMax;
        fprintf(log, "-> MAX: zutaten=%d verkauf=%d\n", targetIng, targetSell);
    }
    ApplyMenuPriceToAllBranchViews(ctx, targetIng, targetSell);

    void* game = *reinterpret_cast<void**>(addr::kGamePtr);
    if (IsPersonnelSubMenuPage(game)) {
        if (SpeedAllowsHeavyUiRefresh()) {
            RequestPersonnelUiRefresh();
            fprintf(log,
                    "UI: Personal-Tab — Personal-Refresh (Sleep-Hook), kein Speisekarten-Repaint\n");
        } else {
            fprintf(log,
                    "UI: Personal-Tab speed>1 — nur RAM (Preise im Preisfenster-Tab sichtbar)\n");
        }
    } else if (!RefreshMenuPriceUi(log)) {
        fprintf(log, "UI refresh fehlgeschlagen (Preisfenster offen?)\n");
    } else if (g_speed > 1) {
        fprintf(log, "UI: Preisfenster-Refresh ok bei speed=%d\n", g_speed);
    }

    if (g_speed <= 1) {
        void* recipeCo = *reinterpret_cast<void**>(br + 0x14dc);
        if (recipeCo && !IsBadReadPtr(recipeCo, 8)) {
            float price = BranchComputeRecipePrice(recipeCo, reinterpret_cast<int>(branch), -999);
            fprintf(log, "Branch_ComputeRecipePrice: %.2f\n", price);
        }
    }
    const bool nowMax = BranchMenuPriceIsMax(br);
    fprintf(log, "naechstes F9 = %s (zutaten=%d verkauf=%d)\n", nowMax ? "MIN (100/10)" : "MAX",
            *ingredientPct, *sellOffset);

    fclose(log);
}

static void DumpBranchPriceBlock(FILE* log, const char* label, void* branch) {
    if (!log || !branch) {
        if (log) fprintf(log, "[%s] branch=NULL\n", label ? label : "?");
        return;
    }
    auto* br = reinterpret_cast<unsigned char*>(branch);
    int pct = *reinterpret_cast<int*>(br + 0x14a8);
    int offset = *reinterpret_cast<int*>(br + 0x14ac);
    int flag1714 = *reinterpret_cast<int*>(br + 0x1714);
    void* recipeCo = *reinterpret_cast<void**>(br + 0x14dc);
    int menuCat = *reinterpret_cast<int*>(br + 0x16f0);

    fprintf(log, "[%s] ptr=%p\n", label, branch);
    fprintf(log, "  +0x14a8 zutaten%% (playtest): %d\n", pct);
    fprintf(log, "  +0x14ac verkaufspreis-Balken (playtest): %d\n", offset);
    fprintf(log, "  +0x14dc recipe company*: %p\n", recipeCo);
    fprintf(log, "  +0x16f0 menu category idx: %d\n", menuCat);
    fprintf(log, "  +0x1714 recompute flag: %d\n", flag1714);
    fprintf(log, "  +0x177c menu ratings[8]:");
    for (int i = 0; i < 8; ++i) {
        int v = *reinterpret_cast<int*>(br + 0x177c + i * 4);
        fprintf(log, " %d", v);
    }
    fprintf(log, "\n");

    if (recipeCo && !IsBadReadPtr(recipeCo, 8)) {
        float price = BranchComputeRecipePrice(recipeCo, reinterpret_cast<int>(branch), -999);
        fprintf(log, "  Branch_ComputeRecipePrice(-999): %.2f\n", price);
    }

    fprintf(log, "  scan +0x1490..+0x14BF (dwords):");
    for (int off = 0x1490; off <= 0x14BC; off += 4) {
        int v = *reinterpret_cast<int*>(br + off);
        if (v != 0) fprintf(log, " +0x%03X=%d", off, v);
    }
    fprintf(log, "\n");
}

static void DebugDumpMenuPrices() {
    FILE* log = OpenBatchLog("w");
    if (!log) return;

    fprintf(log, "=== MENU/PRICE DEBUG (F6) ===\n");
    fprintf(log, "Tip: Menü-Editor öffnen, Preis-Slider bewegen, F6 erneut — +0x14a8/+0x14ac vergleichen.\n\n");

    BranchResolve ctx;
    if (!ResolveBranchContext(&ctx, log)) {
        fclose(log);
        return;
    }

    fprintf(log, "g_BranchMenuCategory: %d\n", *reinterpret_cast<int*>(addr::kBranchMenuCategory));
    fprintf(log, "game+0x98 focus*: %p\n", ctx.gameFocusPtr);
    fprintf(log, "game+0x9c UI branch*: %p\n", ctx.gameUiBranch);
    fprintf(log, "currentBranchIdx: %d\n\n", ctx.branchIdx);

    DumpBranchPriceBlock(log, "branch@company+0x148", ctx.branchMapBranch);
    fprintf(log, "\n");
    if (ctx.gameUiBranch && ctx.gameUiBranch != ctx.branchMapBranch) {
        DumpBranchPriceBlock(log, "branch@game+0x9c", ctx.gameUiBranch);
        fprintf(log, "\n");
    } else if (ctx.gameUiBranch == ctx.branchMapBranch) {
        fprintf(log, "(game+0x9c == company branch)\n\n");
    }

    void* recipeCo = nullptr;
    auto* br = reinterpret_cast<unsigned char*>(ctx.branchMapBranch);
    if (br) recipeCo = *reinterpret_cast<void**>(br + 0x14dc);
    if (!recipeCo && ctx.gameUiBranch) {
        br = reinterpret_cast<unsigned char*>(ctx.gameUiBranch);
        recipeCo = *reinterpret_cast<void**>(br + 0x14dc);
    }

    if (recipeCo && !IsBadReadPtr(recipeCo, 0x120)) {
        fprintf(log, "recipe company @ %p — ints 0x00..0x11C (nonzero / |v|<=10000):\n", recipeCo);
        auto* rc = reinterpret_cast<unsigned char*>(recipeCo);
        for (int off = 0; off <= 0x11C; off += 4) {
            int v = *reinterpret_cast<int*>(rc + off);
            if (v == 0) continue;
            if (v > -20000 && v < 20000)
                fprintf(log, "  +0x%03X = %d\n", off, v);
        }
        if (!IsBadReadPtr(rc + 0x44, 4)) {
            float base = *reinterpret_cast<float*>(rc + 0x44);
            fprintf(log, "  +0x44 float (recipe base / Get_Float44): %.4f\n", base);
        }
    } else {
        fprintf(log, "recipe company: (none)\n");
    }

    fclose(log);
}

static void DebugDumpPersonnel() {
    FILE* log = OpenBatchLog("w");
    if (!log) return;

    fprintf(log, "=== PERSONNEL DEBUG (F7) ===\n");

    BranchResolve ctx;
    if (!ResolveBranchContext(&ctx, log)) {
        fclose(log);
        return;
    }

    void* branch = BranchForGameplay(ctx);
    if (!branch || IsBadReadPtr(branch, 0x1518)) {
        fprintf(log, "FAIL: branch ptr invalid (map=%p ui=%p idx=%d)\n", ctx.branchMapBranch,
                ctx.gameUiBranch, ctx.branchIdx);
        fclose(log);
        return;
    }
    auto* br = reinterpret_cast<unsigned char*>(branch);
    int staffCount = *reinterpret_cast<int*>(br + 0x1514);
    void* staffMap = br + 0x1500;

    fprintf(log, "branch=%p idx=%d staffCount=%d (F8-Branch)\n\n", branch, ctx.branchIdx,
            staffCount);

    for (int si = 0; si < staffCount; ++si) {
        void* slot = IdMapLookup(staffMap, si, nullptr);
        if (!slot) continue;
        void* character = *(void**)slot;
        if (!character || IsBadReadPtr(character, 0x40)) continue;

        auto* c = reinterpret_cast<unsigned char*>(character);
        fprintf(log, "--- staff[%d] char=%p ---\n", si, character);
        const int ratingSkill = RatingClampAdjusted(character);
        const int ratingSpeed = RatingAdjustA(character);
        const int ratingHealth = RatingAdjustB(character);
        fprintf(log,
                "  +0x04 skillVal=%d +0x08 speedVal=%d +0x0C mot=%d +0x10 healthVal=%d\n"
                "  +0x14 skillTmr=%d +0x18 speedTmr=%d +0x20 healthTmr=%d\n"
                "  +0x28 skillLvl=%d +0x2C speedLvl=%d +0x30 healthLvl=%d +0x38 age=%d\n"
                "  Rating: skill=%d speed=%d health=%d  (F8 skip nur wenn jew. Rating>99)\n"
                "  Hinweis: +0x28/+0x2C/+0x30 != Balken-Prozent im Panel (nur Debug)\n"
                "  prof=%u (%s) +0x825 act=%u\n",
                *reinterpret_cast<int*>(c + 0x04), *reinterpret_cast<int*>(c + 0x08),
                *reinterpret_cast<int*>(c + 0x0c), *reinterpret_cast<int*>(c + 0x10),
                *reinterpret_cast<int*>(c + 0x14), *reinterpret_cast<int*>(c + 0x18),
                *reinterpret_cast<int*>(c + 0x20), *reinterpret_cast<int*>(c + 0x28),
                *reinterpret_cast<int*>(c + 0x2c), *reinterpret_cast<int*>(c + 0x30),
                *reinterpret_cast<int*>(c + 0x38), ratingSkill, ratingSpeed, ratingHealth,
                (unsigned)c[0x824], ProfessionName(c[0x824]), (unsigned)c[0x825]);
    }

    fclose(log);
}

struct UpgradeKind {
    unsigned type;
    int timerOffset;
    int valueOffset;   // 0 = kein Value-Cap
    int levelOffset;   // 0 = kein Level-Feld
};

static const UpgradeKind kUpgrades[] = {
    {2, 0x20, 0,    0x30},  // Gesundheit
    {3, 0x18, 0x08, 0x2C},  // Schnelligkeit
    {0, 0x14, 0x04, 0x28},  // Können / Delivery-Skill
};

static const UpgradeKind* UpgradeKindForType(unsigned type) {
    for (const UpgradeKind& k : kUpgrades)
        if (k.type == type) return &k;
    return nullptr;
}

static bool StaffIsTraining(unsigned char* c) {
    if (c[0x825] == 1) return true;
    if (*reinterpret_cast<int*>(c + 0x14) > 0) return true;
    if (*reinterpret_cast<int*>(c + 0x18) > 0) return true;
    if (*reinterpret_cast<int*>(c + 0x1c) > 0) return true;
    if (*reinterpret_cast<int*>(c + 0x20) > 0) return true;
    return false;
}


// F8: upgraden solange Panel-Rating <= 99 (sichtbar unter 100 % — MA-panel-kellner.png).
static bool F8UpgradeHealth(unsigned char* c) {
    return RatingAdjustB(c) <= kRatingUiMax;
}

static bool F8UpgradeSpeed(unsigned char* c) {
    return RatingAdjustA(c) <= kRatingUiMax;
}

static bool F8UpgradeSkill(unsigned char* c) {
    return RatingClampAdjusted(c) <= kRatingUiMax;
}

static bool F8SkillAllowed(unsigned char* c) {
    if (!F8UpgradeSkill(c)) return false;
    if (c[0x824] == kProfessionDelivery && *reinterpret_cast<int*>(c + 0x0c) <= kRatingUiMax)
        return false;  // Einkommen-Balken ~100 % (Gehalt im Spiel, nicht F8)
    return true;
}

static void LogStaffF8Plan(FILE* log, int si, unsigned char* c) {
    if (!log || !c) return;
    const bool skillPhase = !F8UpgradeHealth(c) && !F8UpgradeSpeed(c);
    fprintf(log,
            "staff[%d] rat H=%d Sp=%d Sk=%d | H:%s Sp:%s | Skill:%s%s\n", si, RatingAdjustB(c),
            RatingAdjustA(c), RatingClampAdjusted(c), F8UpgradeHealth(c) ? "JA" : "fertig",
            F8UpgradeSpeed(c) ? "JA" : "fertig",             skillPhase ? (F8SkillAllowed(c) ? "JA" : "nein")
                                                                      : "—",
            skillPhase ? (c[0x824] == kProfessionDelivery && !F8SkillAllowed(c) &&
                                  *reinterpret_cast<int*>(c + 0x0c) <= kRatingUiMax
                              ? " (Lieferbursch: Einkommen-Balken erst 100%)"
                              : "")
                         : " (erst wenn H+Sp fertig)");
}

static bool TryApplyUpgrade(FILE* log, void* branch, int si, void* character, unsigned char* c,
                            unsigned type) {
    const UpgradeKind* kind = UpgradeKindForType(type);
    if (!kind || IsBadReadPtr(character, 4)) return false;

    if (type == 2 && !F8UpgradeHealth(c)) return false;
    if (type == 3 && !F8UpgradeSpeed(c)) return false;
    if (type == 0 && !F8SkillAllowed(c)) return false;

    const int cost = GameGetCostForType(character, kind->type);
    const unsigned ok =
        GameCanAfford(branch, addr::kLedgerTraining, static_cast<float>(cost), 1, -1);
    if ((ok & 0xFF) == 0) {
        fprintf(log, "staff[%d] no money type=%u cost=%d\n", si, kind->type, cost);
        return false;
    }

    CharacterApplyTraining(character, kind->type);
    const int tmrAfter = *reinterpret_cast<int*>(c + kind->timerOffset);
    fprintf(log,
            "staff[%d] APPLIED type=%u cost=%d tmr=%d (prof=%u mot=%d) %s\n", si, kind->type, cost,
            tmrAfter, static_cast<unsigned>(c[0x824]), *reinterpret_cast<int*>(c + 0x0c),
            tmrAfter > 0 ? "ok" : "WARN timer still 0");
    return true;
}

static void RunBatchUpgrade() {
    FILE* log = OpenBatchLog("w");
    if (!log) return;

    BranchResolve ctx;
    if (!ResolveBranchContext(&ctx, log)) {
        fclose(log);
        return;
    }

    void* branch = BranchForGameplay(ctx);
    if (!branch || IsBadReadPtr(branch, 0x1518)) {
        fprintf(log, "FAIL: branch ptr invalid (map=%p ui=%p idx=%d)\n", ctx.branchMapBranch,
                ctx.gameUiBranch, ctx.branchIdx);
        fclose(log);
        return;
    }

    auto* br = reinterpret_cast<unsigned char*>(branch);
    int staffCount = *reinterpret_cast<int*>(br + 0x1514);
    if (staffCount < 0 || staffCount > 128) {
        fprintf(log, "FAIL: staffCount=%d out of range (branch=%p)\n", staffCount, branch);
        fclose(log);
        return;
    }
    void* staffMap = br + 0x1500;

    int totalStaff = 0, upgraded = 0, skipped = 0, idle = 0;

    fprintf(log,
            "=== F8 v2025-12-16l: H+Sp parallel (Rating<=99); dann Skill; UI-Refresh ===\n");

    for (int si = 0; si < staffCount; ++si) {
        void* slot = IdMapLookup(staffMap, si, nullptr);
        if (!slot) continue;

        void* character = *(void**)slot;
        if (!character) continue;

        if (IsBadReadPtr(character, 0x40)) {
            fprintf(log, "staff[%d] bad ptr, stop\n", si);
            break;
        }

        auto* c = reinterpret_cast<unsigned char*>(character);
        totalStaff++;

        if (StaffIsTraining(c)) {
            fprintf(log, "staff[%d] skip: training aktiv (+825/Timer)\n", si);
            skipped++;
            continue;
        }

        LogStaffF8Plan(log, si, c);

        int appliedHere = 0;
        if (F8UpgradeHealth(c)) {
            if (TryApplyUpgrade(log, branch, si, character, c, 2)) appliedHere++;
        }
        if (F8UpgradeSpeed(c)) {
            if (TryApplyUpgrade(log, branch, si, character, c, 3)) appliedHere++;
        }
        if (!F8UpgradeHealth(c) && !F8UpgradeSpeed(c)) {
            if (TryApplyUpgrade(log, branch, si, character, c, 0)) appliedHere++;
        }

        if (appliedHere == 0) {
            fprintf(log, "staff[%d] idle (nichts angewendet)\n", si);
            idle++;
        } else {
            upgraded += appliedHere;
        }
    }

    if (log)
        fprintf(log, "RESULT: staff=%d upgraded=%d skipped=%d idle=%d\n", totalStaff, upgraded,
                skipped, idle);
    if (log) fclose(log);
}

// ============================================================
// Hotkey-Thread: F6/F7/F8/F9 + Speed 1-4
// ============================================================

static void ModInitAfterGameLoad() {
    if (InterlockedCompareExchange(&g_initDone, 1, 0) != 0) return;

    Sleep(1500);
    for (int i = 0; i < 40; ++i) {
        void* game = *reinterpret_cast<void**>(addr::kGamePtr);
        if (game) {
            MEMORY_BASIC_INFORMATION mbi{};
            if (VirtualQuery(game, &mbi, sizeof(mbi)) &&
                (mbi.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_EXECUTE_READ |
                                PAGE_EXECUTE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_WRITECOPY)))
                break;
        }
        Sleep(250);
    }

    SpeedHookResult hooks{};
    if (!g_originalSleep)
        hooks.sleep = HookOneIat(GetModuleHandle(nullptr), "KERNEL32.dll", "Sleep",
                                 (void*)HookedSleep, (void**)&g_originalSleep);
    if (!g_originalQpc)
        hooks.qpc = HookOneIat(GetModuleHandle(nullptr), "KERNEL32.dll",
                               "QueryPerformanceCounter",
                               (void*)HookedQueryPerformanceCounter, (void**)&g_originalQpc);
    if (!g_originalTimeGetTime)
        hooks.tgt = HookOneIat(GetModuleHandle(nullptr), "WINMM.dll", "timeGetTime",
                               (void*)HookedTimeGetTime, (void**)&g_originalTimeGetTime);
    if (!g_originalWaitForSingleObject)
        hooks.wfso = HookOneIat(GetModuleHandle(nullptr), "KERNEL32.dll", "WaitForSingleObject",
                                (void*)HookedWaitForSingleObject,
                                (void**)&g_originalWaitForSingleObject);
    ApplyVerkaufspreisExePatches();
    InterlockedExchange(&g_modReady, 1);
    char mbuf[220];
    snprintf(mbuf, sizeof(mbuf),
             "mod ready v2025-12-16l (Sleep=%d QPC=%d TGT=%d WFSO=%d; F9 Preis-UI @2-4) "
             "F8/F9/1-4",
             hooks.sleep ? 1 : 0, hooks.qpc ? 1 : 0, hooks.tgt ? 1 : 0, hooks.wfso ? 1 : 0);
    WriteModStatus(mbuf);
    if (!hooks.sleep)
        WriteModStatus("WARN: Sleep hook missing — anim speed off");
    if (!hooks.qpc)
        WriteModStatus("WARN: QPC hook missing — calendar may not scale");
    if (!hooks.tgt)
        WriteModStatus("WARN: timeGetTime hook missing");
    if (!hooks.wfso)
        WriteModStatus("WARN: WaitForSingleObject hook missing");
}

static DWORD WINAPI HotkeyThread(LPVOID) {
    ModInitAfterGameLoad();
    bool wasDown[8] = {false};
    for (;;) {
        for (int i = 0; i < 4; i++) {
            int vk = 0x31 + i;
            bool down = (GetAsyncKeyState(vk) & 0x8000) != 0;
            if (down && !wasDown[i]) {
                SetSimSpeed(i + 1);
                char sbuf[64];
                snprintf(sbuf, sizeof(sbuf), "speed set to %d (taste %d)", g_speed, i + 1);
                WriteModStatus(sbuf);
            }
            wasDown[i] = down;
        }

        bool f6 = (GetAsyncKeyState(VK_F6) & 0x8000) != 0;
        if (f6 && !wasDown[4])
            DebugDumpMenuPrices();
        wasDown[4] = f6;

        bool f7 = (GetAsyncKeyState(VK_F7) & 0x8000) != 0;
        if (f7 && !wasDown[5])
            DebugDumpPersonnel();
        wasDown[5] = f7;

        bool f8 = (GetAsyncKeyState(VK_F8) & 0x8000) != 0;
        if (f8 && !wasDown[6]) {
            if (g_modReady) {
                InterlockedExchange(&g_pendingF8Batch, 1);
                WriteModStatus("F8 queued (run on game thread)");
            }
            else {
                FILE* f = OpenBatchLog("w");
                if (f) {
                    fprintf(f, "F8 ignored: mod not ready\n");
                    fclose(f);
                }
            }
        }
        wasDown[6] = f8;

        bool f9 = (GetAsyncKeyState(VK_F9) & 0x8000) != 0;
        if (f9 && !wasDown[7]) {
            if (g_modReady) {
                InterlockedExchange(&g_pendingF9Toggle, 1);
                WriteModStatus("F9 queued (run on game thread)");
            }
            else {
                FILE* f = OpenBatchLog("w");
                if (f) {
                    fprintf(f, "F9 ignored: mod not ready yet (wait ~2s after inject)\n");
                    fclose(f);
                }
            }
        }
        wasDown[7] = f9;

        Sleep(50);
    }
    return 0;
}

// ============================================================
// DllMain
// ============================================================

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        HANDLE t = CreateThread(nullptr, 0, HotkeyThread, nullptr, 0, nullptr);
        if (t) CloseHandle(t);
    }
    return TRUE;
}   