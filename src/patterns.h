#pragma once
#include <cstdint>
#include <windows.h>

enum class Category : uint32_t {
    Health,
    Stamina,
    Ammo,
    Gold,
    DecreaseInt,
    IncreaseFloat,
    PositionVec3,
    ViewMatrix,
    AnglePitch,
    AngleYaw,
    NoReload,
    NoRecoil,
    RunSpeed,
    GameSpeed,
    GodMode,
    FlyMode,
    JumpHeight,
    Invisible,
    Stealth,
    NoFog,
    NoGrass,
    EnemyESP,
    GenericFloat,
    GenericInt
};

struct FloatRange { float lo, hi; };
struct IntRange   { int32_t lo, hi; };

inline constexpr FloatRange kHealthRange    { 1.0f,   2000.0f };
inline constexpr FloatRange kStaminaRange   { 1.0f,   500.0f  };
inline constexpr FloatRange kRunSpeedRange  { 1.0f,   20.0f   };
inline constexpr FloatRange kGameSpeedRange { 0.1f,   10.0f   };
inline constexpr FloatRange kPositionRange  { -100000.0f, 100000.0f };
inline constexpr FloatRange kAnglePitch     { -90.0f,  90.0f   };
inline constexpr FloatRange kAngleYaw       { -360.0f, 360.0f  };
inline constexpr FloatRange kJumpRange      { 1.0f,   100.0f  };
inline constexpr FloatRange kStealthRange   { 0.0f,   1.0f    };
inline constexpr FloatRange kRecoilRange    { 0.0f,   5.0f    };

inline constexpr IntRange   kAmmoRange      { 0,      9999    };
inline constexpr IntRange   kGoldRange      { 0,      1000000000 };
inline constexpr IntRange   kGenericInt     { -1000000, 1000000000 };

inline constexpr int kMinConfidenceWrite = 60;
inline constexpr int kSingleWinnerConf   = 95;

inline constexpr DWORD kScanIntervalMs       = 1000;   // cadence between sampling cycles; must be fast enough to see ammo/health move
inline constexpr DWORD kHotTrackerMs         = 100;
inline constexpr int   kMinScanCycles        = 15;   // scan::kHistory + margin: every cell must hold a full history before the winners may lock in
inline constexpr int   kMaxScanCycles        = 60;
inline constexpr int   kStableCyclesToStop   = 3;
inline constexpr bool  kIncrementalScan      = true;
inline constexpr size_t kReadChunk           = 0x10000;
inline constexpr size_t kMaxCandidatesPerCategory = 96;
inline constexpr size_t kMaxHotRegions       = 32;
inline constexpr uintptr_t kEntityPairMinDist = 0x100;
inline constexpr uintptr_t kEntityPairMaxDist = 0x10000;
inline constexpr int   kScanThreads          = 1;
inline constexpr int   kMaxPointerHops       = 5;
inline constexpr uintptr_t kPointerMaxOffset = 0x2000;
inline constexpr size_t kMaxBFSNodes         = 20000;
inline constexpr size_t kMaxRegionScanBytes  = 0x80000;
inline constexpr int   kPointerChainMinConf  = 60;
inline constexpr int   kHotTrackerMinConf    = 70;
inline constexpr int   kCEConfidenceBonus    = 25;
inline constexpr DWORD kCEPollMs             = 2000;

// Kept for calibration gating and VEH trap labeling.
inline constexpr int   kCalibrationCycles = 3;
inline constexpr int   kTrapIPThreshold   = 5;
inline constexpr DWORD kTrapWatchMs       = 400;
// How often the re-arm thread re-arms watched pages. Each access to a guard
// page disarms it, so this bounds how many accesses one watch window observes.
inline constexpr DWORD kRearmIntervalMs   = 20;

// Behavioral-history scoring: candidates are fingerprinted across cycles,
// not judged from a single two-sample comparison.
inline constexpr size_t kHistoryLength          = 12;
inline constexpr int    kMinHistoryForScoring   = 3;
inline constexpr int    kHealthDropBonus        = 20;
inline constexpr int    kHistoryStableBonus     = 12;
inline constexpr int    kAmmoStepBonus          = 22;
inline constexpr int    kAmmoMaxStableBonus     = 18;
inline constexpr int    kGoldGrowthBonus        = 18;
inline constexpr int    kStaminaCycleBonus      = 18;
inline constexpr int    kMotionContinuityBonus  = 20;
inline constexpr int    kMaxHealthNeighborBonus = 25;

// Static pointer-chain verification: a chain that re-resolves to the same
// candidate across cycles is strong human-style evidence.
inline constexpr int kChainStableBonus = 30;
inline constexpr int kNoChainPenalty   = 20;

// Engine-access profiling via guard pages: does the game's own code touch
// this memory? Live variables are touched by a handful of code paths.
inline constexpr int    kActivityLiveBonus    = 18;
inline constexpr int    kActivityDeadPenalty  = 15;
inline constexpr int    kActivityChaosPenalty = 25;
inline constexpr int    kActivityMaxIPs       = 8;
inline constexpr int    kActivityChaosIPs     = 12;
inline constexpr int    kActivityMinHits      = 3;
inline constexpr DWORD  kActivityWindowMs     = 300;
inline constexpr size_t kActivityPagesPerCycle = 4;

// Intrusive write validation (freeze-test style). Disabled by default:
// writes the candidate value and checks whether the engine reverts it.
inline constexpr bool   kEnableWriteTests   = false;
inline constexpr DWORD  kWriteTestWaitMs    = 300;
inline constexpr int    kWriteTestLiveBonus = 30;
inline constexpr int    kWriteTestCopyPenalty = 10;