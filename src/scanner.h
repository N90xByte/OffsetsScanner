#pragma once
#include <windows.h>
#include <atomic>
#include <thread>
#include <mutex>
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <array>
#include "patterns.h"
#include "memory.h"
#include "pointer_scan.h"
#include "pattern.h"
#include "veh_trap.h"
#include "calibration.h"
#include "hot_tracker.h"
#include "ce_engine.h"

struct Candidate {
    uintptr_t offset = 0;
    uintptr_t absolute = 0;
    Category  category = Category::GenericInt;
    int       confidence = 0;
    int       samples = 0;
    int       hits = 0;
    bool      isTrap = false;
    std::string note;
    double    lastValue = 0.0;
    bool      isFloat = false;
};

struct CategoryBucket {
    std::vector<Candidate> candidates;
};

struct ScanResult {
    std::wstring processName;
    uintptr_t mainModuleBase = 0;
    size_t    mainModuleSize = 0;
    std::unordered_map<Category, CategoryBucket> buckets;
    int       cycleCount = 0;
    bool      allFounded = false;
    bool      ceAvailable = false;
    DWORD     startedAt = 0;
};

struct ThreadLocalResults {
    std::unordered_map<Category, std::vector<Candidate>> buckets;
};

class Scanner {
public:
    bool Start();
    void Stop();
    bool Running() const { return running_.load(); }
    ScanResult Snapshot();

private:
    void Worker();
    void ScanCycle(ScanResult& out);
    bool ShouldStop(const ScanResult& r);

    void ScanRegionPass1(const mem::Region& r, ThreadLocalResults& local);
    void ScanRegionPass2(const mem::Region& r, ThreadLocalResults& local);

    void ScanHealthRangePass1(const mem::Region& r, ThreadLocalResults& local);
    void ScanHealthRangePass2(const mem::Region& r, ThreadLocalResults& local);
    void ScanStaminaRangePass1(const mem::Region& r, ThreadLocalResults& local);
    void ScanStaminaRangePass2(const mem::Region& r, ThreadLocalResults& local);
    void ScanAmmoRange(const mem::Region& r, std::vector<Candidate>& out);
    void ScanGoldRangePass1(const mem::Region& r, ThreadLocalResults& local);
    void ScanGoldRangePass2(const mem::Region& r, ThreadLocalResults& local);
    void ScanDecreaseIntRangePass1(const mem::Region& r, ThreadLocalResults& local);
    void ScanDecreaseIntRangePass2(const mem::Region& r, ThreadLocalResults& local);
    void ScanIncreaseFloatRangePass1(const mem::Region& r, ThreadLocalResults& local);
    void ScanIncreaseFloatRangePass2(const mem::Region& r, ThreadLocalResults& local);
    void ScanPositionRangePass1(const mem::Region& r, ThreadLocalResults& local);
    void ScanPositionRangePass2(const mem::Region& r, ThreadLocalResults& local);
    void ScanPitchRangePass1(const mem::Region& r, ThreadLocalResults& local);
    void ScanPitchRangePass2(const mem::Region& r, ThreadLocalResults& local);
    void ScanYawRangePass1(const mem::Region& r, ThreadLocalResults& local);
    void ScanYawRangePass2(const mem::Region& r, ThreadLocalResults& local);
    void ScanNoReloadRangePass1(const mem::Region& r, ThreadLocalResults& local);
    void ScanNoReloadRangePass2(const mem::Region& r, ThreadLocalResults& local);
    void ScanNoRecoilRangePass1(const mem::Region& r, ThreadLocalResults& local);
    void ScanNoRecoilRangePass2(const mem::Region& r, ThreadLocalResults& local);
    void ScanRunSpeedRangePass1(const mem::Region& r, ThreadLocalResults& local);
    void ScanRunSpeedRangePass2(const mem::Region& r, ThreadLocalResults& local);
    void ScanGameSpeedRange(const mem::Region& r, std::vector<Candidate>& out);
    void ScanStealthRangePass1(const mem::Region& r, ThreadLocalResults& local);
    void ScanStealthRangePass2(const mem::Region& r, ThreadLocalResults& local);

    void ScanViewMatrix(const std::vector<mem::Region>& regions, std::vector<Candidate>& out);
    void ScanNeighborBools(const std::vector<Candidate>& healthCands,
                           const std::vector<Candidate>& positionCands,
                           const std::vector<Candidate>& viewMatrixCands,
                           std::vector<Candidate>& godMode,
                           std::vector<Candidate>& flyMode,
                           std::vector<Candidate>& jumpHeight,
                           std::vector<Candidate>& invisible,
                           std::vector<Candidate>& noFog,
                           std::vector<Candidate>& noGrass);
    void ScanEnemyESP(const std::vector<Candidate>& positionCands,
                      std::vector<Candidate>& out,
                      uintptr_t moduleBase);

    void PointerChainCheck(Candidate& c, uintptr_t moduleBase, size_t moduleSize);
    void TrapCheck(Candidate& c);
    void MergeWithPrevious(ScanResult& out,
                           std::unordered_map<Category, std::vector<Candidate>>& fresh);
    void MergeCEHints(ScanResult& out, const std::vector<CEHint>& hints);

    std::atomic<bool> running_{false};
    std::thread worker_;
    std::mutex mu_;
    ScanResult result_;
    std::vector<mem::Region> hotRegions_;
    int stableCycles_ = 0;
    size_t lastTotalCandidates_ = 0;
    PointerScanner pointerScanner_;
    PatternScanner patternScanner_;
    VEHScanner vehScanner_;
    Calibrator calibrator_;
    HotValueTracker hotTracker_;
    CEEngine ceEngine_;
    std::unordered_set<uintptr_t> failedPagesCache_;
    bool ceRequestSent_ = false;
    DWORD lastCEPoll_ = 0;
};