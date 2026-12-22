#include "scanner.h"
#include "memory.h"
#include "pattern.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <thread>
#include <atomic>
#include <unordered_set>
#include <array>

static bool IsWritableReadable(const mem::Region& r) {
    if (!(r.protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE | PAGE_WRITECOPY))) return false;
    if (r.type != MEM_PRIVATE && r.type != MEM_IMAGE) return false;
    if (r.size < 0x1000) return false;
    if (r.size > 0x40000000) return false;
    return true;
}

static bool IsPlausibleFloat(float f, const FloatRange& rng) {
    return std::isfinite(f) && f >= rng.lo && f <= rng.hi;
}

static std::vector<std::pair<uintptr_t, float>> g_pass1_health;
static std::vector<std::pair<uintptr_t, float>> g_pass1_stamina;
static std::vector<std::pair<uintptr_t, int32_t>> g_pass1_gold;
static std::vector<std::pair<uintptr_t, int32_t>> g_pass1_decrease;
static std::vector<std::pair<uintptr_t, float>> g_pass1_increase;
static std::vector<std::pair<uintptr_t, std::array<float, 3>>> g_pass1_position;
static std::vector<std::pair<uintptr_t, float>> g_pass1_pitch;
static std::vector<std::pair<uintptr_t, float>> g_pass1_yaw;
static std::vector<std::pair<uintptr_t, int32_t>> g_pass1_noreload;
static std::vector<std::pair<uintptr_t, float>> g_pass1_norecoil;
static std::vector<std::pair<uintptr_t, float>> g_pass1_runspeed;
static std::vector<std::pair<uintptr_t, float>> g_pass1_stealth;
static std::mutex g_pass1_mutex;

static void ClearPass1Caches() {
    std::lock_guard lk(g_pass1_mutex);
    g_pass1_health.clear();
    g_pass1_stamina.clear();
    g_pass1_gold.clear();
    g_pass1_decrease.clear();
    g_pass1_increase.clear();
    g_pass1_position.clear();
    g_pass1_pitch.clear();
    g_pass1_yaw.clear();
    g_pass1_noreload.clear();
    g_pass1_norecoil.clear();
    g_pass1_runspeed.clear();
    g_pass1_stealth.clear();
}

bool Scanner::Start() {
    if (running_.exchange(true)) return true;
    result_.startedAt = GetTickCount();
    vehScanner_.Install();
    worker_ = std::thread(&Scanner::Worker, this);
    return true;
}

void Scanner::Stop() {
    if (!running_.exchange(false)) return;
    hotTracker_.Stop();
    if (worker_.joinable()) worker_.join();
    vehScanner_.Uninstall();
    ceEngine_.Cleanup();
}

ScanResult Scanner::Snapshot() {
    std::lock_guard lk(mu_);
    return result_;
}

void Scanner::Worker() {
    Sleep(1500);
    while (running_.load()) {
        ScanResult fresh = result_;
        ScanCycle(fresh);
        {
            std::lock_guard lk(mu_);
            result_ = std::move(fresh);
        }
        if (ShouldStop(result_)) {
            result_.allFounded = true;
            break;
        }
        for (int i = 0; i < (int)(kScanIntervalMs / 50) && running_.load(); ++i) {
            Sleep(50);
        }
    }
}

bool Scanner::ShouldStop(const ScanResult& r) {
    if (r.cycleCount < kMinScanCycles) return false;
    if (r.cycleCount >= kMaxScanCycles) return true;

    size_t total = 0;
    bool allHigh = true;
    const Category core[] = {
        Category::Health, Category::Ammo,
        Category::PositionVec3, Category::ViewMatrix
    };
    for (auto cat : core) {
        auto it = r.buckets.find(cat);
        if (it == r.buckets.end() || it->second.candidates.empty()) {
            allHigh = false;
            continue;
        }
        if (it->second.candidates.front().confidence < 80) allHigh = false;
    }
    for (auto& b : r.buckets) total += b.second.candidates.size();

    if (total == lastTotalCandidates_) {
        stableCycles_++;
    } else {
        stableCycles_ = 0;
        lastTotalCandidates_ = total;
    }

    return allHigh && stableCycles_ >= kStableCyclesToStop && total > 0;
}

void Scanner::ScanRegionPass1(const mem::Region& r, ThreadLocalResults& local) {
    ScanHealthRangePass1(r, local);
    ScanStaminaRangePass1(r, local);
    ScanGoldRangePass1(r, local);
    ScanDecreaseIntRangePass1(r, local);
    ScanIncreaseFloatRangePass1(r, local);
    ScanPositionRangePass1(r, local);
    ScanPitchRangePass1(r, local);
    ScanYawRangePass1(r, local);
    ScanNoReloadRangePass1(r, local);
    ScanNoRecoilRangePass1(r, local);
    ScanRunSpeedRangePass1(r, local);
    ScanStealthRangePass1(r, local);
    ScanAmmoRange(r, local.buckets[Category::Ammo]);
    ScanGameSpeedRange(r, local.buckets[Category::GameSpeed]);
}

void Scanner::ScanRegionPass2(const mem::Region& r, ThreadLocalResults& local) {
    ScanHealthRangePass2(r, local);
    ScanStaminaRangePass2(r, local);
    ScanGoldRangePass2(r, local);
    ScanDecreaseIntRangePass2(r, local);
    ScanIncreaseFloatRangePass2(r, local);
    ScanPositionRangePass2(r, local);
    ScanPitchRangePass2(r, local);
    ScanYawRangePass2(r, local);
    ScanNoReloadRangePass2(r, local);
    ScanNoRecoilRangePass2(r, local);
    ScanRunSpeedRangePass2(r, local);
    ScanStealthRangePass2(r, local);
}

void Scanner::ScanCycle(ScanResult& out) {
    out.cycleCount++;

    if (out.processName.empty()) {
        wchar_t path[MAX_PATH]{};
        GetModuleFileNameW(nullptr, path, MAX_PATH);
        std::wstring p = path;
        auto pos = p.find_last_of(L"\\/");
        out.processName = (pos == std::wstring::npos) ? p : p.substr(pos + 1);
    }

    if (out.mainModuleBase == 0) {
        auto mods = mem::ListModules();
        uintptr_t selfBase = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
        for (auto& m : mods) {
            if (m.base == selfBase) {
                out.mainModuleBase = m.base;
                out.mainModuleSize = m.size;
                pointerScanner_.Initialize(m.base, m.size);
                break;
            }
        }
    }

    auto allRegions = mem::ListRegions();
    std::vector<mem::Region> scanRegions;
    if (kIncrementalScan && !hotRegions_.empty()) {
        scanRegions = hotRegions_;
        std::random_device rd;
        std::mt19937 rng(rd() ^ (unsigned)out.cycleCount);
        for (auto& r : allRegions) {
            if (!IsWritableReadable(r)) continue;
            if (failedPagesCache_.count(r.base)) continue;
            bool isHot = false;
            for (auto& h : hotRegions_) {
                if (r.base == h.base) { isHot = true; break; }
            }
            if (!isHot && (rng() % 4) == 0) scanRegions.push_back(r);
        }
    } else {
        for (auto& r : allRegions) {
            if (IsWritableReadable(r)) scanRegions.push_back(r);
        }
    }

    std::unordered_map<Category, std::vector<Candidate>> fresh;

    ClearPass1Caches();

    {
        std::vector<ThreadLocalResults> locals(kScanThreads);
        std::atomic<size_t> nextIdx{0};
        std::vector<std::thread> threads;

        for (int t = 0; t < kScanThreads; ++t) {
            threads.emplace_back([&, t]() {
                while (true) {
                    size_t idx = nextIdx.fetch_add(1);
                    if (idx >= scanRegions.size()) break;
                    ScanRegionPass1(scanRegions[idx], locals[t]);
                }
            });
        }
        for (auto& th : threads) th.join();

        Sleep(200);

        threads.clear();
        nextIdx.store(0);
        for (int t = 0; t < kScanThreads; ++t) {
            threads.emplace_back([&, t]() {
                while (true) {
                    size_t idx = nextIdx.fetch_add(1);
                    if (idx >= scanRegions.size()) break;
                    ScanRegionPass2(scanRegions[idx], locals[t]);
                }
            });
        }
        for (auto& th : threads) th.join();

        for (auto& local : locals) {
            for (auto& [cat, vec] : local.buckets) {
                auto& dst = fresh[cat];
                dst.insert(dst.end(), vec.begin(), vec.end());
                if (dst.size() > kMaxCandidatesPerCategory * 4) {
                    dst.resize(kMaxCandidatesPerCategory * 4);
                }
            }
        }
    }

    ScanViewMatrix(scanRegions, fresh[Category::ViewMatrix]);

    ScanNeighborBools(fresh[Category::Health],
                      fresh[Category::PositionVec3],
                      fresh[Category::ViewMatrix],
                      fresh[Category::GodMode],
                      fresh[Category::FlyMode],
                      fresh[Category::JumpHeight],
                      fresh[Category::Invisible],
                      fresh[Category::NoFog],
                      fresh[Category::NoGrass]);

    ScanEnemyESP(fresh[Category::PositionVec3],
                 fresh[Category::EnemyESP],
                 out.mainModuleBase);

    for (auto& [cat, vec] : fresh) {
        std::sort(vec.begin(), vec.end(),
                  [](const Candidate& a, const Candidate& b) {
                      return a.confidence > b.confidence;
                  });
        if (vec.size() > kMaxCandidatesPerCategory)
            vec.resize(kMaxCandidatesPerCategory);

        for (auto& c : vec) {
            calibrator_.Observe(cat, c.lastValue);
        }
    }

    MergeWithPrevious(out, fresh);

    out.ceAvailable = ceEngine_.Detect();

    if (out.ceAvailable) {
        if (!ceRequestSent_ && out.cycleCount == 2) {
            ceEngine_.RequestHelp(GetCurrentProcessId(), out.mainModuleBase);
            ceRequestSent_ = true;
        }
        DWORD now = GetTickCount();
        if (ceRequestSent_ && (now - lastCEPoll_) >= kCEPollMs) {
            auto hints = ceEngine_.ReadResults();
            if (!hints.empty()) {
                MergeCEHints(out, hints);
            }
            lastCEPoll_ = now;
        }
    }

    if (out.cycleCount >= kCalibrationCycles) {
        for (auto& [cat, bucket] : out.buckets) {
            auto cal = calibrator_.Get(cat);
            if (!cal.valid) continue;
            for (auto& c : bucket.candidates) {
                if (c.isFloat && (c.lastValue < cal.lo || c.lastValue > cal.hi)) {
                    c.confidence = std::max(0, c.confidence - 20);
                    c.note += "; out-of-calibrated-range";
                }
            }
        }
    }

    {
        std::vector<HotTarget> targets;
        for (auto& [cat, bucket] : out.buckets) {
            for (size_t i = 0; i < std::min<size_t>(4, bucket.candidates.size()); ++i) {
                auto& c = bucket.candidates[i];
                if (c.confidence >= kHotTrackerMinConf) {
                    HotTarget ht;
                    ht.addr = c.absolute;
                    ht.category = cat;
                    ht.isFloat = c.isFloat;
                    ht.lastValue = c.lastValue;
                    ht.confidence = c.confidence;
                    targets.push_back(ht);
                }
            }
        }
        if (out.cycleCount == 1) {
            hotTracker_.Start(targets);
        } else {
            hotTracker_.UpdateTargets(targets);
        }
    }

    hotRegions_.clear();
    for (auto& [cat, bucket] : out.buckets) {
        for (size_t i = 0; i < std::min<size_t>(3, bucket.candidates.size()); ++i) {
            auto& c = bucket.candidates[i];
            MEMORY_BASIC_INFORMATION mbi{};
            if (VirtualQueryEx(mem::OpenTargetProcess(), (LPCVOID)c.absolute,
                               &mbi, sizeof(mbi))) {
                mem::Region r;
                r.base = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
                r.size = mbi.RegionSize;
                r.protect = mbi.Protect;
                r.type = mbi.Type;
                bool exists = false;
                for (auto& h : hotRegions_) {
                    if (h.base == r.base) { exists = true; break; }
                }
                if (!exists) hotRegions_.push_back(r);
                if (hotRegions_.size() >= kMaxHotRegions) break;
            }
        }
        if (hotRegions_.size() >= kMaxHotRegions) break;
    }

    if (out.cycleCount % 5 == 0 && vehScanner_.Install()) {
        for (auto& [cat, bucket] : out.buckets) {
            for (size_t i = 0; i < std::min<size_t>(2, bucket.candidates.size()); ++i) {
                uintptr_t page = bucket.candidates[i].absolute & ~0xFFFull;
                vehScanner_.WatchPage(page);
            }
        }
    }

    auto hotSnap = hotTracker_.Snapshot();
    for (auto& ht : hotSnap) {
        for (auto& [cat, bucket] : out.buckets) {
            for (auto& c : bucket.candidates) {
                if (c.absolute == ht.addr && c.confidence < ht.confidence) {
                    c.confidence = ht.confidence;
                    c.lastValue = ht.lastValue;
                }
            }
        }
    }

    for (auto& [cat, bucket] : out.buckets) {
        for (auto& c : bucket.candidates) {
            if (c.offset == 0) c.offset = c.absolute - out.mainModuleBase;
            if (c.confidence > 40) {
                TrapCheck(c);
                uintptr_t page = c.absolute & ~0xFFFull;
                if (vehScanner_.IsTrap(page)) {
                    c.isTrap = true;
                    c.confidence = std::max(0, c.confidence - 30);
                    c.note += "; VEH-TRAP";
                }
                if (c.confidence >= kPointerChainMinConf && c.samples >= 2) {
                    PointerChainCheck(c, out.mainModuleBase, out.mainModuleSize);
                }
            }
        }
        std::sort(bucket.candidates.begin(), bucket.candidates.end(),
                  [](const Candidate& a, const Candidate& b) {
                      return a.confidence > b.confidence;
                  });
    }
}

void Scanner::MergeWithPrevious(
    ScanResult& out,
    std::unordered_map<Category, std::vector<Candidate>>& fresh) {

    for (auto& [cat, vec] : fresh) {
        auto& prevBucket = out.buckets[cat];

        for (auto& nw : vec) {
            for (auto& old : prevBucket.candidates) {
                if (old.absolute == nw.absolute) {
                    nw.samples = old.samples + 1;
                    nw.hits = old.hits + 1;
                    nw.confidence = std::min(100, nw.confidence + 8);
                    break;
                }
            }
        }

        for (auto& old : prevBucket.candidates) {
            bool found = false;
            for (auto& nw : vec) {
                if (nw.absolute == old.absolute) { found = true; break; }
            }
            if (!found) {
                old.confidence = std::max(0, old.confidence - 15);
                old.samples++;
                if (old.confidence >= 10) vec.push_back(old);
            }
        }

        std::sort(vec.begin(), vec.end(),
                  [](const Candidate& a, const Candidate& b) {
                      return a.confidence > b.confidence;
                  });
        if (vec.size() > kMaxCandidatesPerCategory)
            vec.resize(kMaxCandidatesPerCategory);

        prevBucket.candidates = std::move(vec);
    }
}

void Scanner::MergeCEHints(ScanResult& out, const std::vector<CEHint>& hints) {
    for (auto& h : hints) {
        auto& bucket = out.buckets[h.category];
        bool found = false;
        for (auto& c : bucket.candidates) {
            if (c.absolute == h.absolute) {
                c.confidence = std::min(100, c.confidence + h.confidence);
                c.note += "; CE-verified";
                found = true;
                break;
            }
        }
        if (!found) {
            Candidate c;
            c.absolute = h.absolute;
            c.offset = (out.mainModuleBase && h.absolute >= out.mainModuleBase)
                       ? (h.absolute - out.mainModuleBase) : 0;
            c.category = h.category;
            c.confidence = h.confidence;
            c.samples = 1;
            c.hits = 1;
            c.isFloat = (h.category == Category::Health ||
                         h.category == Category::Stamina);
            c.lastValue = 0.0;
            c.note = "CE-hint";
            bucket.candidates.push_back(c);
        }
    }
}

void Scanner::ScanHealthRangePass1(const mem::Region& r, ThreadLocalResults&) {
    size_t chunk = std::min<size_t>(r.size, kMaxRegionScanBytes);
    std::vector<uint8_t> buf(chunk);
    size_t got = mem::ReadRegionChunked(r.base, buf.data(), chunk);
    if (got < 4) return;
    std::vector<std::pair<uintptr_t, float>> local;
    for (size_t off = 0; off + 4 <= got; off += 4) {
        float f = *reinterpret_cast<float*>(buf.data() + off);
        if (IsPlausibleFloat(f, kHealthRange)) {
            local.push_back({r.base + off, f});
            if (local.size() >= 512) break;
        }
    }
    std::lock_guard lk(g_pass1_mutex);
    g_pass1_health.insert(g_pass1_health.end(), local.begin(), local.end());
}

void Scanner::ScanHealthRangePass2(const mem::Region&, ThreadLocalResults& local) {
    std::vector<std::pair<uintptr_t, float>> snapshot;
    {
        std::lock_guard lk(g_pass1_mutex);
        snapshot = g_pass1_health;
    }
    for (auto& [addr, v1] : snapshot) {
        float f2 = 0.0f;
        size_t got = 0;
        if (!mem::ReadProcess(addr, &f2, 4, &got) || got != 4) continue;
        if (!IsPlausibleFloat(f2, kHealthRange)) continue;

        int conf = 30;
        std::string note = "stable";
        if (f2 < v1 && (v1 - f2) < 500.0f) { conf = 72; note = "decreased"; }
        else if (std::fabs(f2 - v1) < 0.001f) { conf = 45; note = "stable"; }
        else if (f2 > v1) { conf = 25; note = "increased"; }

        Candidate c;
        c.absolute = addr;
        c.confidence = conf;
        c.samples = 2;
        c.hits = (conf >= 72) ? 2 : 1;
        c.category = Category::Health;
        c.lastValue = (double)f2;
        c.isFloat = true;
        c.note = note;
        local.buckets[Category::Health].push_back(c);
    }
}

void Scanner::ScanStaminaRangePass1(const mem::Region& r, ThreadLocalResults&) {
    size_t chunk = std::min<size_t>(r.size, kMaxRegionScanBytes);
    std::vector<uint8_t> buf(chunk);
    size_t got = mem::ReadRegionChunked(r.base, buf.data(), chunk);
    if (got < 4) return;
    std::vector<std::pair<uintptr_t, float>> local;
    for (size_t off = 0; off + 4 <= got; off += 4) {
        float f = *reinterpret_cast<float*>(buf.data() + off);
        if (IsPlausibleFloat(f, kStaminaRange)) {
            local.push_back({r.base + off, f});
            if (local.size() >= 512) break;
        }
    }
    std::lock_guard lk(g_pass1_mutex);
    g_pass1_stamina.insert(g_pass1_stamina.end(), local.begin(), local.end());
}

void Scanner::ScanStaminaRangePass2(const mem::Region&, ThreadLocalResults& local) {
    std::vector<std::pair<uintptr_t, float>> snapshot;
    {
        std::lock_guard lk(g_pass1_mutex);
        snapshot = g_pass1_stamina;
    }
    for (auto& [addr, v1] : snapshot) {
        float f2 = 0.0f;
        size_t got = 0;
        if (!mem::ReadProcess(addr, &f2, 4, &got) || got != 4) continue;
        if (!IsPlausibleFloat(f2, kStaminaRange)) continue;

        int conf = 25;
        std::string note = "stable";
        if (f2 < v1 && (v1 - f2) < 100.0f) { conf = 65; note = "stamina-like decrease"; }
        else if (std::fabs(f2 - v1) < 0.001f) { conf = 35; note = "stable"; }

        Candidate c;
        c.absolute = addr;
        c.confidence = conf;
        c.samples = 2;
        c.hits = (conf >= 65) ? 2 : 1;
        c.category = Category::Stamina;
        c.lastValue = (double)f2;
        c.isFloat = true;
        c.note = note;
        local.buckets[Category::Stamina].push_back(c);
    }
}

void Scanner::ScanAmmoRange(const mem::Region& r, std::vector<Candidate>& out) {
    size_t chunk = std::min<size_t>(r.size, kMaxRegionScanBytes);
    std::vector<uint8_t> buf(chunk);
    size_t got = mem::ReadRegionChunked(r.base, buf.data(), chunk);
    if (got < 8) return;
    for (size_t off = 0; off + 8 <= got; off += 4) {
        const int32_t* v = reinterpret_cast<const int32_t*>(buf.data() + off);
        if (CheckIntPairBlock(v)) {
            Candidate c;
            c.absolute = r.base + off;
            c.confidence = 50;
            c.samples = 1;
            c.hits = 1;
            c.category = Category::Ammo;
            c.lastValue = (double)v[0];
            c.isFloat = false;
            c.note = "int pair (cur<=max)";
            out.push_back(c);
            if (out.size() >= kMaxCandidatesPerCategory) return;
        }
    }
}

void Scanner::ScanGoldRangePass1(const mem::Region& r, ThreadLocalResults&) {
    size_t chunk = std::min<size_t>(r.size, kMaxRegionScanBytes);
    std::vector<uint8_t> buf(chunk);
    size_t got = mem::ReadRegionChunked(r.base, buf.data(), chunk);
    if (got < 4) return;
    std::vector<std::pair<uintptr_t, int32_t>> local;
    for (size_t off = 0; off + 4 <= got; off += 4) {
        int32_t v = *reinterpret_cast<int32_t*>(buf.data() + off);
        if (v > 100 && v < kGoldRange.hi) {
            local.push_back({r.base + off, v});
            if (local.size() >= 512) break;
        }
    }
    std::lock_guard lk(g_pass1_mutex);
    g_pass1_gold.insert(g_pass1_gold.end(), local.begin(), local.end());
}

void Scanner::ScanGoldRangePass2(const mem::Region&, ThreadLocalResults& local) {
    std::vector<std::pair<uintptr_t, int32_t>> snapshot;
    {
        std::lock_guard lk(g_pass1_mutex);
        snapshot = g_pass1_gold;
    }
    for (auto& [addr, v1] : snapshot) {
        int32_t v2 = 0;
        size_t got = 0;
        if (!mem::ReadProcess(addr, &v2, 4, &got) || got != 4) continue;
        if (v2 > v1) {
            Candidate c;
            c.absolute = addr;
            c.confidence = 58;
            c.samples = 2;
            c.hits = 2;
            c.category = Category::Gold;
            c.lastValue = (double)v2;
            c.isFloat = false;
            c.note = "increasing int";
            local.buckets[Category::Gold].push_back(c);
        }
    }
}

void Scanner::ScanDecreaseIntRangePass1(const mem::Region& r, ThreadLocalResults&) {
    size_t chunk = std::min<size_t>(r.size, kMaxRegionScanBytes);
    std::vector<uint8_t> buf(chunk);
    size_t got = mem::ReadRegionChunked(r.base, buf.data(), chunk);
    if (got < 4) return;
    std::vector<std::pair<uintptr_t, int32_t>> local;
    for (size_t off = 0; off + 4 <= got; off += 4) {
        int32_t v = *reinterpret_cast<int32_t*>(buf.data() + off);
        if (v > 0 && v < kGenericInt.hi) {
            local.push_back({r.base + off, v});
            if (local.size() >= 512) break;
        }
    }
    std::lock_guard lk(g_pass1_mutex);
    g_pass1_decrease.insert(g_pass1_decrease.end(), local.begin(), local.end());
}

void Scanner::ScanDecreaseIntRangePass2(const mem::Region&, ThreadLocalResults& local) {
    std::vector<std::pair<uintptr_t, int32_t>> snapshot;
    {
        std::lock_guard lk(g_pass1_mutex);
        snapshot = g_pass1_decrease;
    }
    for (auto& [addr, v1] : snapshot) {
        int32_t v2 = 0;
        size_t got = 0;
        if (!mem::ReadProcess(addr, &v2, 4, &got) || got != 4) continue;
        if (v2 < v1 && v2 >= 0) {
            Candidate c;
            c.absolute = addr;
            c.confidence = 55;
            c.samples = 2;
            c.hits = 2;
            c.category = Category::DecreaseInt;
            c.lastValue = (double)v2;
            c.isFloat = false;
            c.note = "decreasing int";
            local.buckets[Category::DecreaseInt].push_back(c);
        }
    }
}

void Scanner::ScanIncreaseFloatRangePass1(const mem::Region& r, ThreadLocalResults&) {
    size_t chunk = std::min<size_t>(r.size, kMaxRegionScanBytes);
    std::vector<uint8_t> buf(chunk);
    size_t got = mem::ReadRegionChunked(r.base, buf.data(), chunk);
    if (got < 4) return;
    std::vector<std::pair<uintptr_t, float>> local;
    for (size_t off = 0; off + 4 <= got; off += 4) {
        float f = *reinterpret_cast<float*>(buf.data() + off);
        if (std::isfinite(f) && f > 0.1f && f < 100000.0f) {
            local.push_back({r.base + off, f});
            if (local.size() >= 512) break;
        }
    }
    std::lock_guard lk(g_pass1_mutex);
    g_pass1_increase.insert(g_pass1_increase.end(), local.begin(), local.end());
}

void Scanner::ScanIncreaseFloatRangePass2(const mem::Region&, ThreadLocalResults& local) {
    std::vector<std::pair<uintptr_t, float>> snapshot;
    {
        std::lock_guard lk(g_pass1_mutex);
        snapshot = g_pass1_increase;
    }
    for (auto& [addr, v1] : snapshot) {
        float f2 = 0.0f;
        size_t got = 0;
        if (!mem::ReadProcess(addr, &f2, 4, &got) || got != 4) continue;
        if (f2 > v1 && (f2 - v1) < 1000.0f) {
            Candidate c;
            c.absolute = addr;
            c.confidence = 52;
            c.samples = 2;
            c.hits = 2;
            c.category = Category::IncreaseFloat;
            c.lastValue = (double)f2;
            c.isFloat = true;
            c.note = "increasing float";
            local.buckets[Category::IncreaseFloat].push_back(c);
        }
    }
}

void Scanner::ScanPositionRangePass1(const mem::Region& r, ThreadLocalResults&) {
    size_t chunk = std::min<size_t>(r.size, kMaxRegionScanBytes);
    std::vector<uint8_t> buf(chunk);
    size_t got = mem::ReadRegionChunked(r.base, buf.data(), chunk);
    if (got < 12) return;
    std::vector<std::pair<uintptr_t, std::array<float, 3>>> local;
    for (size_t off = 0; off + 12 <= got; off += 4) {
        const float* p = reinterpret_cast<const float*>(buf.data() + off);
        if (CheckPositionBlock(p)) {
            local.push_back({r.base + off, {p[0], p[1], p[2]}});
            if (local.size() >= 512) break;
        }
    }
    std::lock_guard lk(g_pass1_mutex);
    g_pass1_position.insert(g_pass1_position.end(), local.begin(), local.end());
}

void Scanner::ScanPositionRangePass2(const mem::Region&, ThreadLocalResults& local) {
    std::vector<std::pair<uintptr_t, std::array<float, 3>>> snapshot;
    {
        std::lock_guard lk(g_pass1_mutex);
        snapshot = g_pass1_position;
    }
    for (auto& [addr, p1] : snapshot) {
        float x2 = 0, y2 = 0, z2 = 0;
        size_t got = 0;
        if (!mem::ReadProcess(addr, &x2, 4, &got) || got != 4) continue;
        if (!mem::ReadProcess(addr + 4, &y2, 4, &got) || got != 4) continue;
        if (!mem::ReadProcess(addr + 8, &z2, 4, &got) || got != 4) continue;

        int changed = 0;
        if (std::fabs(x2 - p1[0]) > 0.05f) changed++;
        if (std::fabs(y2 - p1[1]) > 0.05f) changed++;
        if (std::fabs(z2 - p1[2]) > 0.05f) changed++;

        if (changed >= 2) {
            Candidate c;
            c.absolute = addr;
            c.confidence = 55 + (changed * 10);
            c.samples = 2;
            c.hits = 2;
            c.category = Category::PositionVec3;
            c.lastValue = (double)x2;
            c.isFloat = true;
            c.note = "vec3 changed " + std::to_string(changed) + "/3";
            local.buckets[Category::PositionVec3].push_back(c);
        } else if (changed == 0 && (std::fabs(x2) > 10.0f || std::fabs(y2) > 10.0f)) {
            Candidate c;
            c.absolute = addr;
            c.confidence = 35;
            c.samples = 2;
            c.hits = 1;
            c.category = Category::PositionVec3;
            c.lastValue = (double)x2;
            c.isFloat = true;
            c.note = "vec3 static (player still?)";
            local.buckets[Category::PositionVec3].push_back(c);
        }
    }
}

void Scanner::ScanViewMatrix(const std::vector<mem::Region>& regions,
                             std::vector<Candidate>& out) {
    auto matches = patternScanner_.ScanViewMatrixPattern(regions);
    for (auto& pm : matches) {
        Candidate c;
        c.absolute = pm.addr;
        c.confidence = pm.confidence;
        c.samples = 1;
        c.hits = 1;
        c.category = Category::ViewMatrix;
        c.lastValue = 0.0;
        c.isFloat = true;
        c.note = "pattern-matched 4x4";
        out.push_back(c);
        if (out.size() >= kMaxCandidatesPerCategory) return;
    }
}

void Scanner::ScanPitchRangePass1(const mem::Region& r, ThreadLocalResults&) {
    size_t chunk = std::min<size_t>(r.size, kMaxRegionScanBytes);
    std::vector<uint8_t> buf(chunk);
    size_t got = mem::ReadRegionChunked(r.base, buf.data(), chunk);
    if (got < 4) return;
    std::vector<std::pair<uintptr_t, float>> local;
    for (size_t off = 0; off + 4 <= got; off += 4) {
        float f = *reinterpret_cast<float*>(buf.data() + off);
        if (IsPlausibleFloat(f, kAnglePitch)) {
            local.push_back({r.base + off, f});
            if (local.size() >= 512) break;
        }
    }
    std::lock_guard lk(g_pass1_mutex);
    g_pass1_pitch.insert(g_pass1_pitch.end(), local.begin(), local.end());
}

void Scanner::ScanPitchRangePass2(const mem::Region&, ThreadLocalResults& local) {
    std::vector<std::pair<uintptr_t, float>> snapshot;
    {
        std::lock_guard lk(g_pass1_mutex);
        snapshot = g_pass1_pitch;
    }
    for (auto& [addr, v1] : snapshot) {
        float f2 = 0.0f;
        size_t got = 0;
        if (!mem::ReadProcess(addr, &f2, 4, &got) || got != 4) continue;
        if (!IsPlausibleFloat(f2, kAnglePitch)) continue;
        float delta = std::fabs(f2 - v1);
        if (delta > 0.3f && delta < 90.0f) {
            Candidate c;
            c.absolute = addr;
            c.confidence = 50;
            c.samples = 2;
            c.hits = 2;
            c.category = Category::AnglePitch;
            c.lastValue = (double)f2;
            c.isFloat = true;
            c.note = "pitch float changed";
            local.buckets[Category::AnglePitch].push_back(c);
        }
    }
}

void Scanner::ScanYawRangePass1(const mem::Region& r, ThreadLocalResults&) {
    size_t chunk = std::min<size_t>(r.size, kMaxRegionScanBytes);
    std::vector<uint8_t> buf(chunk);
    size_t got = mem::ReadRegionChunked(r.base, buf.data(), chunk);
    if (got < 4) return;
    std::vector<std::pair<uintptr_t, float>> local;
    for (size_t off = 0; off + 4 <= got; off += 4) {
        float f = *reinterpret_cast<float*>(buf.data() + off);
        if (IsPlausibleFloat(f, kAngleYaw) && std::fabs(f) > 90.0f) {
            local.push_back({r.base + off, f});
            if (local.size() >= 512) break;
        }
    }
    std::lock_guard lk(g_pass1_mutex);
    g_pass1_yaw.insert(g_pass1_yaw.end(), local.begin(), local.end());
}

void Scanner::ScanYawRangePass2(const mem::Region&, ThreadLocalResults& local) {
    std::vector<std::pair<uintptr_t, float>> snapshot;
    {
        std::lock_guard lk(g_pass1_mutex);
        snapshot = g_pass1_yaw;
    }
    for (auto& [addr, v1] : snapshot) {
        float f2 = 0.0f;
        size_t got = 0;
        if (!mem::ReadProcess(addr, &f2, 4, &got) || got != 4) continue;
        if (!IsPlausibleFloat(f2, kAngleYaw) || std::fabs(f2) <= 90.0f) continue;
        float delta = std::fabs(f2 - v1);
        if (delta > 0.3f && delta < 180.0f) {
            Candidate c;
            c.absolute = addr;
            c.confidence = 50;
            c.samples = 2;
            c.hits = 2;
            c.category = Category::AngleYaw;
            c.lastValue = (double)f2;
            c.isFloat = true;
            c.note = "yaw float changed";
            local.buckets[Category::AngleYaw].push_back(c);
        }
    }
}

void Scanner::ScanNoReloadRangePass1(const mem::Region& r, ThreadLocalResults&) {
    size_t chunk = std::min<size_t>(r.size, kMaxRegionScanBytes);
    std::vector<uint8_t> buf(chunk);
    size_t got = mem::ReadRegionChunked(r.base, buf.data(), chunk);
    if (got < 12) return;
    std::vector<std::pair<uintptr_t, int32_t>> local;
    for (size_t off = 4; off + 8 <= got; off += 4) {
        int32_t v = *reinterpret_cast<int32_t*>(buf.data() + off);
        if (v >= 1 && v <= 999) {
            int32_t prev = *reinterpret_cast<int32_t*>(buf.data() + off - 4);
            int32_t next = *reinterpret_cast<int32_t*>(buf.data() + off + 4);
            if (prev == 0 || next == 0) {
                local.push_back({r.base + off, v});
                if (local.size() >= 512) break;
            }
        }
    }
    std::lock_guard lk(g_pass1_mutex);
    g_pass1_noreload.insert(g_pass1_noreload.end(), local.begin(), local.end());
}

void Scanner::ScanNoReloadRangePass2(const mem::Region&, ThreadLocalResults& local) {
    std::vector<std::pair<uintptr_t, int32_t>> snapshot;
    {
        std::lock_guard lk(g_pass1_mutex);
        snapshot = g_pass1_noreload;
    }
    for (auto& [addr, v1] : snapshot) {
        int32_t v2 = 0;
        size_t got = 0;
        if (!mem::ReadProcess(addr, &v2, 4, &got) || got != 4) continue;
        if (v2 >= 1 && v2 <= 999) {
            int32_t prev = 0, next = 0;
            if (addr >= 4) mem::ReadProcess(addr - 4, &prev, 4, &got);
            mem::ReadProcess(addr + 4, &next, 4, &got);
            if (prev == 0 || next == 0) {
                Candidate c;
                c.absolute = addr;
                c.confidence = 60;
                c.samples = 2;
                c.hits = 2;
                c.category = Category::NoReload;
                c.lastValue = (double)v2;
                c.isFloat = false;
                c.note = "stays>=1 with zero neighbor";
                local.buckets[Category::NoReload].push_back(c);
            }
        }
    }
}

void Scanner::ScanNoRecoilRangePass1(const mem::Region& r, ThreadLocalResults&) {
    size_t chunk = std::min<size_t>(r.size, kMaxRegionScanBytes);
    std::vector<uint8_t> buf(chunk);
    size_t got = mem::ReadRegionChunked(r.base, buf.data(), chunk);
    if (got < 4) return;
    std::vector<std::pair<uintptr_t, float>> local;
    for (size_t off = 0; off + 4 <= got; off += 4) {
        float f = *reinterpret_cast<float*>(buf.data() + off);
        if (IsPlausibleFloat(f, kRecoilRange)) {
            local.push_back({r.base + off, f});
            if (local.size() >= 512) break;
        }
    }
    std::lock_guard lk(g_pass1_mutex);
    g_pass1_norecoil.insert(g_pass1_norecoil.end(), local.begin(), local.end());
}

void Scanner::ScanNoRecoilRangePass2(const mem::Region&, ThreadLocalResults& local) {
    std::vector<std::pair<uintptr_t, float>> snapshot;
    {
        std::lock_guard lk(g_pass1_mutex);
        snapshot = g_pass1_norecoil;
    }
    for (auto& [addr, v1] : snapshot) {
        float f2 = 0.0f;
        size_t got = 0;
        if (!mem::ReadProcess(addr, &f2, 4, &got) || got != 4) continue;
        if (!IsPlausibleFloat(f2, kRecoilRange)) continue;
        float delta = std::fabs(f2 - v1);
        if (delta > 0.01f && delta < 5.0f) {
            Candidate c;
            c.absolute = addr;
            c.confidence = 42;
            c.samples = 2;
            c.hits = 2;
            c.category = Category::NoRecoil;
            c.lastValue = (double)f2;
            c.isFloat = true;
            c.note = "recoil-like float oscillating";
            local.buckets[Category::NoRecoil].push_back(c);
        }
    }
}

void Scanner::ScanRunSpeedRangePass1(const mem::Region& r, ThreadLocalResults&) {
    size_t chunk = std::min<size_t>(r.size, kMaxRegionScanBytes);
    std::vector<uint8_t> buf(chunk);
    size_t got = mem::ReadRegionChunked(r.base, buf.data(), chunk);
    if (got < 4) return;
    std::vector<std::pair<uintptr_t, float>> local;
    for (size_t off = 0; off + 4 <= got; off += 4) {
        float f = *reinterpret_cast<float*>(buf.data() + off);
        if (IsPlausibleFloat(f, kRunSpeedRange)) {
            local.push_back({r.base + off, f});
            if (local.size() >= 512) break;
        }
    }
    std::lock_guard lk(g_pass1_mutex);
    g_pass1_runspeed.insert(g_pass1_runspeed.end(), local.begin(), local.end());
}

void Scanner::ScanRunSpeedRangePass2(const mem::Region&, ThreadLocalResults& local) {
    std::vector<std::pair<uintptr_t, float>> snapshot;
    {
        std::lock_guard lk(g_pass1_mutex);
        snapshot = g_pass1_runspeed;
    }
    for (auto& [addr, v1] : snapshot) {
        float f2 = 0.0f;
        size_t got = 0;
        if (!mem::ReadProcess(addr, &f2, 4, &got) || got != 4) continue;
        if (IsPlausibleFloat(f2, kRunSpeedRange) && std::fabs(f2 - v1) > 0.1f) {
            Candidate c;
            c.absolute = addr;
            c.confidence = 55;
            c.samples = 2;
            c.hits = 2;
            c.category = Category::RunSpeed;
            c.lastValue = (double)f2;
            c.isFloat = true;
            c.note = "speed-like float changed";
            local.buckets[Category::RunSpeed].push_back(c);
        }
    }
}

void Scanner::ScanGameSpeedRange(const mem::Region& r, std::vector<Candidate>& out) {
    size_t chunk = std::min<size_t>(r.size, kMaxRegionScanBytes);
    std::vector<uint8_t> buf(chunk);
    size_t got = mem::ReadRegionChunked(r.base, buf.data(), chunk);
    if (got < 4) return;
    for (size_t off = 0; off + 4 <= got; off += 4) {
        float f = *reinterpret_cast<float*>(buf.data() + off);
        if (std::isfinite(f) && f >= 0.5f && f <= 2.0f &&
            std::fabs(f - 1.0f) < 0.1f) {
            Candidate c;
            c.absolute = r.base + off;
            c.confidence = 45;
            c.samples = 1;
            c.hits = 1;
            c.category = Category::GameSpeed;
            c.lastValue = (double)f;
            c.isFloat = true;
            c.note = "float near 1.0";
            out.push_back(c);
            if (out.size() >= kMaxCandidatesPerCategory) return;
        }
    }
}

void Scanner::ScanStealthRangePass1(const mem::Region& r, ThreadLocalResults&) {
    size_t chunk = std::min<size_t>(r.size, kMaxRegionScanBytes);
    std::vector<uint8_t> buf(chunk);
    size_t got = mem::ReadRegionChunked(r.base, buf.data(), chunk);
    if (got < 4) return;
    std::vector<std::pair<uintptr_t, float>> local;
    for (size_t off = 0; off + 4 <= got; off += 4) {
        float f = *reinterpret_cast<float*>(buf.data() + off);
        if (IsPlausibleFloat(f, kStealthRange)) {
            local.push_back({r.base + off, f});
            if (local.size() >= 512) break;
        }
    }
    std::lock_guard lk(g_pass1_mutex);
    g_pass1_stealth.insert(g_pass1_stealth.end(), local.begin(), local.end());
}

void Scanner::ScanStealthRangePass2(const mem::Region&, ThreadLocalResults& local) {
    std::vector<std::pair<uintptr_t, float>> snapshot;
    {
        std::lock_guard lk(g_pass1_mutex);
        snapshot = g_pass1_stealth;
    }
    for (auto& [addr, v1] : snapshot) {
        float f2 = 0.0f;
        size_t got = 0;
        if (!mem::ReadProcess(addr, &f2, 4, &got) || got != 4) continue;
        if (IsPlausibleFloat(f2, kStealthRange) && std::fabs(f2 - v1) > 0.1f) {
            Candidate c;
            c.absolute = addr;
            c.confidence = 50;
            c.samples = 2;
            c.hits = 2;
            c.category = Category::Stealth;
            c.lastValue = (double)f2;
            c.isFloat = true;
            c.note = "stealth-like float changed";
            local.buckets[Category::Stealth].push_back(c);
        }
    }
}

void Scanner::ScanNeighborBools(const std::vector<Candidate>& healthCands,
                                const std::vector<Candidate>& positionCands,
                                const std::vector<Candidate>& viewMatrixCands,
                                std::vector<Candidate>& godMode,
                                std::vector<Candidate>& flyMode,
                                std::vector<Candidate>& jumpHeight,
                                std::vector<Candidate>& invisible,
                                std::vector<Candidate>& noFog,
                                std::vector<Candidate>& noGrass) {
    auto hasStructSupport = [](uintptr_t addr,
                               const std::vector<Candidate>& support) -> int {
        int count = 0;
        for (auto& s : support) {
            uintptr_t dist = (addr > s.absolute) ? (addr - s.absolute) : (s.absolute - addr);
            if (dist < 64) count++;
        }
        return count;
    };

    for (auto& h : healthCands) {
        if (h.confidence < 50) continue;
        uint8_t buf[256];
        size_t got = 0;
        uintptr_t start = (h.absolute >= 128) ? h.absolute - 128 : 0;
        if (start == 0) continue;
        if (!mem::ReadProcess(start, buf, 256, &got) || got != 256) continue;

        for (int delta = -64; delta <= 64; delta++) {
            if (delta == 0) continue;
            int idx = 128 + delta;
            if (idx < 0 || idx >= 256) continue;
            uint8_t b = buf[idx];
            if (b == 0 || b == 1) {
                uintptr_t addr = h.absolute + delta;
                if (hasStructSupport(addr, healthCands) + hasStructSupport(addr, positionCands) < 3) continue;
                Candidate c;
                c.absolute = addr;
                c.confidence = (delta >= -16 && delta <= 16) ? 45 : 35;
                c.samples = 1;
                c.hits = 1;
                c.category = (delta >= -16 && delta <= 16) ? Category::GodMode : Category::Invisible;
                c.lastValue = (double)b;
                c.isFloat = false;
                c.note = (delta >= -16 && delta <= 16)
                         ? "bool near health (struct-supported)"
                         : "bool farther from health (struct-supported)";
                if (c.category == Category::GodMode) godMode.push_back(c);
                else invisible.push_back(c);
            }
        }
    }

    for (auto& p : positionCands) {
        if (p.confidence < 50) continue;
        uint8_t buf[256];
        size_t got = 0;
        uintptr_t start = (p.absolute >= 128) ? p.absolute - 128 : 0;
        if (start == 0) continue;
        if (!mem::ReadProcess(start, buf, 256, &got) || got != 256) continue;

        for (int delta = -64; delta <= 64; delta++) {
            if (delta == 0) continue;
            int idx = 128 + delta;
            if (idx < 0 || idx >= 256) continue;
            uint8_t b = buf[idx];
            if (b == 0 || b == 1) {
                uintptr_t addr = p.absolute + delta;
                if (hasStructSupport(addr, positionCands) + hasStructSupport(addr, healthCands) < 3) continue;
                Candidate c;
                c.absolute = addr;
                c.confidence = 45;
                c.samples = 1;
                c.hits = 1;
                c.category = Category::FlyMode;
                c.lastValue = (double)b;
                c.isFloat = false;
                c.note = "bool near position (struct-supported)";
                flyMode.push_back(c);
            }
        }

        for (int delta = -16; delta <= 16; delta += 4) {
            if (delta == 0) continue;
            int idx = 128 + delta;
            if (idx < 0 || idx + 4 > 256) continue;
            float f = *reinterpret_cast<float*>(buf + idx);
            if (IsPlausibleFloat(f, kJumpRange)) {
                uintptr_t addr = p.absolute + delta;
                if (hasStructSupport(addr, positionCands) + hasStructSupport(addr, healthCands) < 3) continue;
                Candidate c;
                c.absolute = addr;
                c.confidence = 40;
                c.samples = 1;
                c.hits = 1;
                c.category = Category::JumpHeight;
                c.lastValue = (double)f;
                c.isFloat = true;
                c.note = "float near position (struct-supported)";
                jumpHeight.push_back(c);
            }
        }
    }

    for (auto& v : viewMatrixCands) {
        if (v.confidence < 60) continue;
        uint8_t buf[256];
        size_t got = 0;
        uintptr_t start = (v.absolute >= 128) ? v.absolute - 128 : 0;
        if (start == 0) continue;
        if (!mem::ReadProcess(start, buf, 256, &got) || got != 256) continue;

        for (int delta = -64; delta <= 64; delta++) {
            if (delta == 0) continue;
            int idx = 128 + delta;
            if (idx < 0 || idx >= 256) continue;
            uint8_t b = buf[idx];
            if (b == 0 || b == 1) {
                uintptr_t addr = v.absolute + delta;
                if (hasStructSupport(addr, viewMatrixCands) < 3) continue;
                Candidate c;
                c.absolute = addr;
                c.confidence = (delta >= -32 && delta <= 32) ? 35 : 30;
                c.samples = 1;
                c.hits = 1;
                c.category = (delta >= -32 && delta <= 32) ? Category::NoFog : Category::NoGrass;
                c.lastValue = (double)b;
                c.isFloat = false;
                c.note = (delta >= -32 && delta <= 32)
                         ? "bool near viewmatrix (struct-supported)"
                         : "bool farther from viewmatrix (struct-supported)";
                if (c.category == Category::NoFog) noFog.push_back(c);
                else noGrass.push_back(c);
            }
        }
    }
}

void Scanner::ScanEnemyESP(const std::vector<Candidate>& positionCands,
                           std::vector<Candidate>& out,
                           uintptr_t moduleBase) {
    (void)moduleBase;
    std::vector<Candidate> sorted = positionCands;
    std::sort(sorted.begin(), sorted.end(),
              [](const Candidate& a, const Candidate& b) {
                  return a.absolute < b.absolute;
              });

    for (size_t i = 0; i < sorted.size(); ++i) {
        for (size_t j = i + 1; j < sorted.size(); ++j) {
            uintptr_t dist = sorted[j].absolute - sorted[i].absolute;
            if (dist < kEntityPairMinDist) continue;
            if (dist > kEntityPairMaxDist) break;

            std::string stride;
            {
                char buf[32];
                std::snprintf(buf, sizeof(buf), "%llX", (unsigned long long)dist);
                stride = buf;
            }

            auto chains = pointerScanner_.FindChainsTo(sorted[i].absolute, 2);
            int chainBonus = 0;
            std::string chainNote;
            if (!chains.empty()) {
                chainBonus = 15;
                chainNote = "; chain-" + std::to_string(chains.front().offsets.size()) + "-hop";
            }

            Candidate c;
            c.absolute = sorted[i].absolute;
            c.confidence = 45 + chainBonus;
            c.samples = 1;
            c.hits = 1;
            c.category = Category::EnemyESP;
            c.lastValue = (double)sorted[i].lastValue;
            c.isFloat = true;
            c.note = "entity array candidate (stride=0x" + stride + ")" + chainNote;
            out.push_back(c);
            if (out.size() >= kMaxCandidatesPerCategory) return;
        }
    }
}

void Scanner::PointerChainCheck(Candidate& c, uintptr_t moduleBase, size_t moduleSize) {
	(void)moduleSize;
    size_t dataSize = 0;
    uintptr_t dataSec = mem::GetSectionByName(moduleBase, ".data", &dataSize);
    if (!dataSec || dataSize < 8) return;

    auto chains = pointerScanner_.FindChainsTo(c.absolute, 4);
    if (!chains.empty()) {
        int best = chains.front().confidence;
        c.confidence = std::min(100, c.confidence + (best / 5));
        c.note += "; chain-" + std::to_string(chains.front().offsets.size()) + "-hop";
        return;
    }

    size_t limit = std::min<size_t>(dataSize, 0x200000);
    size_t got = 0;
    for (uintptr_t p = dataSec; p + 8 <= dataSec + limit; p += 8) {
        uintptr_t val = 0;
        if (!mem::ReadProcess(p, &val, 8, &got) || got != 8) continue;
        if (val <= c.absolute && c.absolute - val < 0x1000) {
            c.confidence = std::min(100, c.confidence + 20);
            c.note += "; static-anchored";
            return;
        }
    }
}

void Scanner::TrapCheck(Candidate& c) {
    MEMORY_BASIC_INFORMATION mbi{};
    if (!VirtualQueryEx(mem::OpenTargetProcess(), (LPCVOID)c.absolute,
                        &mbi, sizeof(mbi))) return;
    if (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) {
        c.isTrap = true;
        c.confidence = std::max(0, c.confidence - 40);
        c.note += "; TRAP-PAGE";
    }
}