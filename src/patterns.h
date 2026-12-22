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

inline constexpr DWORD kScanIntervalMs       = 5000;
inline constexpr DWORD kHotTrackerMs         = 100;
inline constexpr int   kMinScanCycles        = 6;
inline constexpr int   kMaxScanCycles        = 60;
inline constexpr int   kStableCyclesToStop   = 3;
inline constexpr bool  kIncrementalScan      = true;
inline constexpr size_t kReadChunk           = 0x10000;
inline constexpr size_t kMaxCandidatesPerCategory = 96;
inline constexpr size_t kMaxHotRegions       = 32;
inline constexpr uintptr_t kEntityPairMinDist = 0x100;
inline constexpr uintptr_t kEntityPairMaxDist = 0x10000;
inline constexpr int   kScanThreads          = 4;
inline constexpr int   kMaxPointerHops       = 5;
inline constexpr uintptr_t kPointerMaxOffset = 0x2000;
inline constexpr int   kTrapIPThreshold      = 5;
inline constexpr DWORD kTrapWatchMs          = 400;
inline constexpr int   kCalibrationCycles    = 3;
inline constexpr size_t kMaxBFSNodes         = 100000;
inline constexpr size_t kMaxRegionScanBytes  = 0x80000;
inline constexpr int   kPointerChainMinConf  = 60;
inline constexpr int   kHotTrackerMinConf    = 70;
inline constexpr int   kCEConfidenceBonus    = 25;
inline constexpr DWORD kCEPollMs             = 2000;