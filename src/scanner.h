#pragma once
#include <windows.h>
#include <atomic>
#include <thread>
#include <mutex>
#include <string>
#include <vector>
#include <unordered_map>
#include <array>
#include "patterns.h"
#include "memory.h"
#include "veh_trap.h"
#include "scan_core.h"
#include "flat_map.h"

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

    // Behavioral fingerprint accumulated across cycles.
    std::vector<double> history;
    int       consecutiveHits = 0;
    int       consecutiveMisses = 0;

    // Engine-access profile collected from guard-page VEH data.
    int       accessIPs = 0;
    int       accessHits = 0;
    // Classified core fields (other categories) within +-0x40 of this one.
    int       structNeighbors = 0;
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

    // One sampling pass over every writable region: pushes a new sample into
    // each tracked cell and creates cells for words worth tracking.
    void SampleAllRegions();
    // Turns tracked cells into classified candidates and merges them into out.
    void ClassifyAll(ScanResult& out);
    bool IsSelfMemory(uintptr_t allocBase) const;
    bool ChunkIsUniform(const uint32_t* w, size_t n) const;
    void EvictStale();
    void LockToPlayerStruct(std::unordered_map<Category, std::vector<Candidate>>& fresh);

    std::atomic<bool> running_{false};
    std::thread worker_;
    std::mutex mu_;
    ScanResult result_;

    VEHScanner vehScanner_;

    // Tracked state, owned by the worker thread only.
    FlatCellMap<scan::Cell> cells_;
    size_t   cellsSeen_ = 0;
    int      stableCycles_ = 0;
    size_t   lastWinnerSig_ = 0;
    uintptr_t moduleBase_ = 0;
    size_t    moduleSize_ = 0;

    // Memory the scanner itself owns. Everything it allocates for its own
    // working data lives in VirtualAlloc blocks registered here, so the
    // sampling pass can skip it by AllocationBase and never read its own
    // table back as "game" data. The process heap is scanned like any other
    // memory; only these blocks and thread stacks are excluded.
    std::vector<uintptr_t> selfAllocs_;
    void*                  readBuf_ = nullptr;     // chunk buffer, one VirtualAlloc
    std::vector<mem::OwnedRegion> regions_;        // refreshed every cycle
    bool     tableFullLogged_ = false;             // EvictStale already ran this cycle
    size_t   tableFullEvictions_ = 0;
};
