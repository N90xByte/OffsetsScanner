#include "scanner.h"
#include "scan_classify.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdio>

// ---------------------------------------------------------------------------
// OffScanner core: a single sampling pass per cycle, multi-cycle history.
//
// The previous design (two passes 200ms apart, 24 per-category scanners)
// only ever saw a value that changed inside one 200ms window, which a real
// game rarely does: health moves when you are hit, ammo when you shoot. This
// design samples every writable region once per cycle, keeps a short history
// per address, and classifies from the shape of that history.
// ---------------------------------------------------------------------------

namespace {

constexpr size_t kCellTableSlots = 1u << 20;    // 1M slots x 96 B = 96 MB max; load capped at 70% (~730k cells)
constexpr int    kCellMinSamples  = 3;        // fewer samples than this: cannot classify
constexpr int    kCellMaxMisses   = 2;        // address gone this many cycles: forget it
constexpr size_t kMinEvictBatch   = 20000;   // when the table is full, free at least this many slots
constexpr size_t kPlayerMargin    = 0x100;    // slack around the anchored fields: a player struct keeps its other fields within this of ammo/gold/health

bool IsScannableRegion(const mem::Region& r) {
    if (!(r.protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE | PAGE_WRITECOPY))) return false;
    if (r.type != MEM_PRIVATE && r.type != MEM_IMAGE) return false;
    if (r.size < 0x1000 || r.size > 0x10000000) return false;
    return true;
}

// Is this word worth tracking at all? Tracking every plausible number in the
// process fills the table with unrelated data (render buffers, hash tables,
// random floats) long before the player struct is reached. Only words inside
// a category's value band are tracked; the history then decides which band.
bool WorthTracking(float f, int32_t i, bool& plausibleF, bool& plausibleI) {
    plausibleF = scan::PlausibleFloat(f);
    plausibleI = scan::PlausibleInt(i);
    if (!plausibleF && !plausibleI) return false;
    // Float view inside any band we classify on?
    const FloatRange bands[] = {
        kHealthRange, kStaminaRange, kRunSpeedRange, kGameSpeedRange,
        kPositionRange, kAnglePitch, kAngleYaw, kJumpRange, kStealthRange, kRecoilRange,
    };
    if (plausibleF) {
        for (auto& b : bands) {
            if (f >= b.lo && f <= b.hi) return true;
        }
    }
    // Int view inside any band? Ammo/gold/health never reach 10 million; the
    // heap of a real process is full of counters and handles that do, and
    // tracking them fills the table with noise before the player is reached.
    if (plausibleI && i <= 10000000) return true;
    return false;
}

}   // namespace

bool Scanner::Start() {
    if (running_.exchange(true)) return true;
    result_.startedAt = GetTickCount();
    auto mods = mem::ListModules();
    if (!mods.empty()) { moduleBase_ = mods[0].base; moduleSize_ = mods[0].size; }
    result_.mainModuleBase = moduleBase_;
    result_.mainModuleSize = moduleSize_;

    // Working memory: one reservation for the cell table, one for the chunk
    // buffer. Both are registered so the sampler skips them.
    if (!cells_.Init(kCellTableSlots)) { running_.store(false); return false; }
    readBuf_ = VirtualAlloc(nullptr, kReadChunk, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!readBuf_) { cells_.Destroy(); running_.store(false); return false; }
    selfAllocs_.push_back(cells_.AllocBase());
    selfAllocs_.push_back((uintptr_t)readBuf_);

    vehScanner_.Install();
    vehScanner_.RefreshHeapRanges();
    worker_ = std::thread(&Scanner::Worker, this);
    return true;
}

void Scanner::Stop() {
    if (!running_.exchange(false)) return;
    if (worker_.joinable()) worker_.join();
    vehScanner_.Uninstall();
    if (readBuf_) { VirtualFree(readBuf_, 0, MEM_RELEASE); readBuf_ = nullptr; }
    cells_.Destroy();
    selfAllocs_.clear();
}

ScanResult Scanner::Snapshot() {
    std::lock_guard lk(mu_);
    return result_;
}

void Scanner::Worker() {
    Sleep(1500);
    while (running_.load()) {
        ScanResult fresh;
        {
            std::lock_guard lk(mu_);
            fresh = result_;
        }
        fresh.buckets.clear();
        ScanCycle(fresh);
        {
            std::lock_guard lk(mu_);
            result_ = std::move(fresh);
        }
        if (ShouldStop(result_)) {
            std::lock_guard lk(mu_);
            result_.allFounded = true;
            break;
        }
        for (int i = 0; i < (int)(kScanIntervalMs / 50) && running_.load(); ++i) Sleep(50);
    }
}

bool Scanner::ShouldStop(const ScanResult& r) {
    if (r.cycleCount < kMinScanCycles) return false;
    if (r.cycleCount >= kMaxScanCycles) return true;

    bool allHigh = true;
    const Category core[] = { Category::Health, Category::Ammo, Category::PositionVec3 };
    for (auto cat : core) {
        auto it = r.buckets.find(cat);
        if (it == r.buckets.end() || it->second.candidates.empty()) { allHigh = false; continue; }
        if (it->second.candidates.front().confidence < 80) allHigh = false;
    }
    // Stability is about the winners, not the field: with thousands of
    // tracked cells the candidate count wobbles every cycle, so a stable
    // total never happens. The scan is done when the core winners keep their
    // address for several cycles in a row.
    size_t sig = 0;
    for (auto cat : core) {
        auto it = r.buckets.find(cat);
        if (it != r.buckets.end() && !it->second.candidates.empty())
            sig = sig * 1000003u + (size_t)it->second.candidates.front().absolute + (size_t)cat * 31u;
        else
            sig = sig * 1000003u + (size_t)cat * 31u + 1u;
    }
    if (sig == lastWinnerSig_) stableCycles_++; else { stableCycles_ = 0; lastWinnerSig_ = sig; }
    return allHigh && stableCycles_ >= kStableCyclesToStop;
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
            if (m.base == selfBase) { out.mainModuleBase = m.base; out.mainModuleSize = m.size; break; }
        }
        moduleBase_ = out.mainModuleBase;
        moduleSize_ = out.mainModuleSize;
    }

    // Heap segments come and go; re-snapshot before sampling so this cycle
    // skips (and never guards) pages that became heap since the last one.
    vehScanner_.RefreshHeapRanges();
    if (GetEnvironmentVariableA("OFFSCAN_DEBUG", nullptr, 0))
        if (FILE* f; fopen_s(&f, "C:\\Users\\Elyas\\AppData\\Local\\Temp\\offscanner_debug.log", "a") == 0 && f) {
            fprintf(f, "cycle %d: sampling begin (regions=%zu)\n", out.cycleCount, regions_.size()); fclose(f);
        }
    SampleAllRegions();
    if (GetEnvironmentVariableA("OFFSCAN_DEBUG", nullptr, 0))
        if (FILE* f; fopen_s(&f, "C:\\Users\\Elyas\\AppData\\Local\\Temp\\offscanner_debug.log", "a") == 0 && f) {
            fprintf(f, "cycle %d: sampling end cells=%zu evictions=%zu\n", out.cycleCount, cells_.Size(), tableFullEvictions_); fclose(f);
        }
    ClassifyAll(out);
}

bool Scanner::IsSelfMemory(uintptr_t allocBase) const {
    for (uintptr_t a : selfAllocs_) if (a == allocBase) return true;
    return false;
}

// A 64 KB chunk that is all one repeated 8-byte pattern (zero, -1, or any
// constant) carries no changing value. Games reserve hundreds of MB like this
// (untyped pools, cleared buffers); skipping it costs one pass over the
// buffer and saves a hash lookup per word.
bool Scanner::ChunkIsUniform(const uint32_t* w, size_t n) const {
    if (n < 2) return true;
    const uint64_t first = *(const uint64_t*)w;
    const uint64_t* q = (const uint64_t*)w;
    for (size_t i = 1; i < n / 2; ++i) if (q[i] != first) return false;
    return true;
}

void Scanner::SampleAllRegions() {
    // Every tracked cell is "missed" this cycle until the pass sees it again.
    cells_.ForEachCommitted([](uintptr_t, scan::Cell& c) { ++c.misses; });

    regions_ = mem::OwnedRegionTable();
    // Thread stacks end in a PAGE_GUARD region; every committed region that
    // directly follows a guard page is therefore a stack and is skipped.
    std::vector<uintptr_t> stackBases;
    for (size_t i = 1; i < regions_.size(); ++i)
        if (regions_[i - 1].protect & PAGE_GUARD) stackBases.push_back(regions_[i].base);
    std::sort(stackBases.begin(), stackBases.end());

    auto* buf = (uint8_t*)readBuf_;
    for (const auto& r : regions_) {
        if (!IsScannableRegion(r)) continue;
        if (std::binary_search(stackBases.begin(), stackBases.end(), r.base)) continue;
        // The scanner's own table and buffers. Nothing else is excluded: the
        // process heap is game memory as far as this pass is concerned.
        if (IsSelfMemory(r.allocBase)) continue;

        for (size_t off = 0; off + 4 <= r.size; off += kReadChunk) {
            size_t n = std::min(kReadChunk, r.size - off);
            size_t got = mem::ReadRegionChunked(r.base + off, buf, n);
            if (got < 4) continue;
            const uint32_t* w = reinterpret_cast<const uint32_t*>(buf);
            const size_t nw = got / 4;
            if (ChunkIsUniform(w, nw)) continue;

            for (size_t i = 0; i < nw; ++i) {
                const uint32_t bits = w[i];
                float f; std::memcpy(&f, &bits, 4);
                int32_t iv = (int32_t)bits;
                bool pf, pi;
                if (!WorthTracking(f, iv, pf, pi)) continue;
                uintptr_t addr = r.base + off + i * 4;
                if (scan::Cell* c = cells_.Find(addr)) {
                    c->Push(f, iv, pf, pi);
                    c->misses = 0;
                    continue;
                }
                bool inserted = false;
                scan::Cell* c = cells_.Insert(addr, inserted);
                if (!c && !tableFullLogged_) {
                    // Table full: make room once per cycle, not once per word
                    // (re-running the purge for every remaining word is what
                    // turns a full table into a hang).
                    tableFullLogged_ = true;
                    EvictStale();
                    c = cells_.Insert(addr, inserted);
                }
                if (c) { c->Push(f, iv, pf, pi); c->misses = 0; }
            }
        }
    }
    tableFullLogged_ = false;
    // Forget addresses that disappeared.
    cells_.EraseIf([](const scan::Cell& c) { return c.misses > kCellMaxMisses; });
    cellsSeen_ = cells_.Size();
}

// Final pass: pin every category to the player struct. The three fields that
// cannot be mistaken for noise (integer ammo and gold, health with a constant
// max twin) vote on where the player lives. When at least two of them sit
// within reach of each other, the window is the span they cover plus a
// margin on both sides, and every other category keeps only the candidates
// inside it. The span is measured, not assumed: a struct may keep its angles
// 0x100 away from its health, and a fixed-size window would cut them off.
// Angles and speeds look the same in an NPC, a projectile or the heap, so
// without this they can tie with the player's own copy and win at random.
// With no agreement the vote is abandoned and nothing is filtered: a wrong
// anchor is worse than none.
void Scanner::LockToPlayerStruct(std::unordered_map<Category, std::vector<Candidate>>& fresh) {
    // Anchors: the top candidate of every category that is hard to fake.
    // Integer ammo/gold, health with a constant twin, and a resolved vec3 run
    // (three adjacent floats moving together) do not occur in heap noise by
    // accident, while a single angle or speed word does.
    auto top = [&](Category c) -> const Candidate* {
        auto it = fresh.find(c);
        return (it != fresh.end() && !it->second.empty()) ? &it->second.front() : nullptr;
    };
    const Category anchorCats[] = { Category::Ammo, Category::Gold, Category::Health, Category::PositionVec3 };
    std::vector<const Candidate*> anchors;
    for (Category c : anchorCats) if (const Candidate* k = top(c)) anchors.push_back(k);

    // Find the largest cluster of anchors that fit inside one struct-sized
    // span. A noise winner sits alone; the real fields agree with each other.
    size_t bestFirst = 0, bestLast = 0, bestCount = 0;
    std::sort(anchors.begin(), anchors.end(), [](const Candidate* a, const Candidate* b) { return a->absolute < b->absolute; });
    for (size_t i = 0; i < anchors.size(); ++i) {
        size_t j = i;
        while (j + 1 < anchors.size() && anchors[j + 1]->absolute - anchors[i]->absolute <= 2 * kPlayerMargin) ++j;
        if (j - i + 1 > bestCount) { bestCount = j - i + 1; bestFirst = i; bestLast = j; }
    }
    if (bestCount < 2) return;

    const uintptr_t bestLo = anchors[bestFirst]->absolute > kPlayerMargin ? anchors[bestFirst]->absolute - kPlayerMargin : 0;
    const uintptr_t bestHi = anchors[bestLast]->absolute + kPlayerMargin;

    for (auto& [cat, vec] : fresh) {
        std::vector<Candidate> kept, outside;
        for (const Candidate& k : vec)
            (k.absolute >= bestLo && k.absolute <= bestHi ? kept : outside).push_back(k);
        if (!kept.empty()) { vec.swap(kept); continue; }
        // Nothing of this category sits in the player window. Reporting the
        // outsider as if it were found would be a lie; keep it, but demoted,
        // so the reader can see the field is a guess.
        for (Candidate& k : outside) k.confidence = k.confidence / 2;
        if (!outside.empty()) vec.swap(outside);
    }
}

// The table is full: drop the cells that carry the least information so
// addresses from regions not reached yet can still get in. Order matters:
//  1. young cells that never changed (they have no history to lose),
//  2. old cells that never changed, unless they sit next to a moving cell
//     (a max-health/max-ammo twin is constant by nature and must survive).
// Cells that did change are never evicted.
void Scanner::EvictStale() {
    FlatCellMap<scan::Cell>& cells = cells_;
    // 1. young, never-changed cells: nothing to lose
    size_t gone = cells_.EraseIf([](const scan::Cell& c) { return c.samples < kCellMinSamples && c.LifeChanges() == 0; });
    if (gone < kMinEvictBatch) {
        // 2. old never-changed cells, unless one of their +-4 neighbours moves
        //    (that constant is the mover's max-value twin and must survive).
        auto nearMover = [&](uintptr_t k) {
            for (uintptr_t d : { (uintptr_t)4, (uintptr_t)-4 }) {
                const scan::Cell* n = cells.Find(k + d);
                if (n && n->LifeChanges() > 0) return true;
            }
            return false;
        };
        gone += cells_.EraseIfKey([&](uintptr_t k, const scan::Cell& c) {
            return c.LifeChanges() == 0 && !nearMover(k);
        });
    }
    tableFullEvictions_ += gone;
}

void Scanner::ClassifyAll(ScanResult& out) {
    // Pass 1: classify every tracked cell on its own history.
    std::vector<scan::Scored> hits;
    hits.reserve(cells_.Size());
    cells_.ForEachCommitted([&](uintptr_t addr, scan::Cell& c) {
        if (c.Count() < kCellMinSamples) return;
        scan::Neighbors nb;
        nb.minus1 = cells_.Find(addr - 4);
        nb.plus1  = cells_.Find(addr + 4);
        nb.plus2  = cells_.Find(addr + 8);
        scan::Hit h;
        if (!scan::Classify(addr, c, nb, h)) return;
        hits.push_back({ h, &c });
    });
    std::sort(hits.begin(), hits.end(), [](const scan::Scored& a, const scan::Scored& b) { return a.hit.addr < b.hit.addr; });
    scan::ResolveVec3Runs(hits);

    // Pass 2: structural score. A real player struct is a cluster: health,
    // stamina, ammo, gold and position sit within a few dozen bytes of each
    // other, while a noise word that happens to match one pattern sits alone.
    // Every classified field of another category within +-0x40 raises the
    // confidence, so the struct wins over an isolated match with equal history.
    std::unordered_map<Category, std::vector<Candidate>> fresh;
    for (size_t i = 0; i < hits.size(); ++i) {
        int neighbours = 0, before = 0, after = 0;
        auto coreCat = [](Category c) {
            switch (c) {
                case Category::Health: case Category::Stamina: case Category::Ammo:
                case Category::Gold:   case Category::PositionVec3:
                case Category::AnglePitch: case Category::AngleYaw: return true;
                default: return false;
            }
        };
        for (size_t j = i > 0 ? i - 1 : 0; j > 0 && hits[i].hit.addr - hits[j].hit.addr <= 0x40; --j)
            if (hits[j].hit.cat != hits[i].hit.cat && coreCat(hits[j].hit.cat)) { ++neighbours; ++before; }
        for (size_t j = i + 1; j < hits.size() && hits[j].hit.addr - hits[i].hit.addr <= 0x40; ++j)
            if (hits[j].hit.cat != hits[i].hit.cat && coreCat(hits[j].hit.cat)) { ++neighbours; ++after; }
        int conf = hits[i].hit.conf + std::min(neighbours, 4) * 5;
        // A lone word is weaker evidence than one inside a cluster, but a
        // spread-out player struct genuinely has fields with no neighbour
        // within 0x40, so the penalty is small and never decisive on its own.
        if (neighbours == 0) conf -= 6;
        if (conf > 99) conf = 99;

        const auto& c = *hits[i].cell;
        // A constant fits several speed bands at once; file it under each.
        Category cats[3]; int ncats = 1;
        cats[0] = hits[i].hit.cat;
        if (hits[i].hit.cat == Category::RunSpeed && c.Constant()) {
            double v = c.Max();
            ncats = 0;
            if (v >= kRunSpeedRange.lo && v <= kRunSpeedRange.hi) cats[ncats++] = Category::RunSpeed;
            if (v >= kGameSpeedRange.lo && v <= kGameSpeedRange.hi) cats[ncats++] = Category::GameSpeed;
            if (v >= kJumpRange.lo && v <= kJumpRange.hi) cats[ncats++] = Category::JumpHeight;
        }
        for (int ci = 0; ci < ncats; ++ci) {
            Candidate k;
            k.absolute   = hits[i].hit.addr;
            k.offset     = (hits[i].hit.addr >= moduleBase_) ? (hits[i].hit.addr - moduleBase_) : hits[i].hit.addr;
            k.category   = cats[ci];
            k.confidence = conf;
            k.structNeighbors = neighbours;
            k.samples    = (int)c.Count();
            k.hits       = c.Changes();
            k.isFloat    = !hits[i].hit.isInt;
            k.lastValue  = c.Newest();
            k.history.assign(c.Count(), 0.0);
            for (size_t n = 0; n < c.Count(); ++n) k.history[n] = c.At(n);
            fresh[cats[ci]].push_back(std::move(k));
        }
    }

    // Keep the full sorted list until LockToPlayerStruct has narrowed it to
    // the player struct: truncating to 12 before anchoring drops a real field
    // whenever heap noise happens to tie or beat it on raw score.
    for (auto& [cat, vec] : fresh) {
        std::sort(vec.begin(), vec.end(), [](const Candidate& a, const Candidate& b) {
            if (a.confidence != b.confidence) return a.confidence > b.confidence;
            // Equal confidence: the field inside the busier struct is the
            // likelier one; address order is only the final, arbitrary tiebreak.
            if (a.structNeighbors != b.structNeighbors) return a.structNeighbors > b.structNeighbors;
            if (a.samples != b.samples) return a.samples > b.samples;
            return a.absolute < b.absolute;
        });
    }
    LockToPlayerStruct(fresh);
    for (auto& [cat, vec] : fresh) {
        if (vec.size() > kMaxCandidatesPerCategory) vec.resize(kMaxCandidatesPerCategory);
    }
    out.buckets.clear();
    for (auto& [cat, vec] : fresh) out.buckets[cat].candidates = std::move(vec);

    // Diagnostic counters, only when OFFSCAN_DEBUG is set in the environment.
    if (GetEnvironmentVariableA("OFFSCAN_DEBUG", nullptr, 0)) {
        size_t total = cells_.Size(), withSamples = 0, classified = 0;
        int maxSamples = 0;
        cells_.ForEachCommitted([&](uintptr_t, scan::Cell& c) {
            if (c.Count() >= kCellMinSamples) ++withSamples;
            maxSamples = std::max(maxSamples, (int)c.Count());
        });
        for (auto& [cat, v] : out.buckets) classified += v.candidates.size();
        char b[1024];
        snprintf(b, sizeof b, "cycle %d cells=%zu withSamples=%zu classified=%zu maxSamples=%d\n",
                 out.cycleCount, total, withSamples, classified, maxSamples);
        OutputDebugStringA(b);
        // Trace the struct the fake game reports through the probe file.
        char pb[MAX_PATH]{};
        if (GetEnvironmentVariableA("FAKE_GAME_PROBE_FILE", pb, sizeof pb) ||
            GetEnvironmentVariableA("OFFSCAN_PROBE", pb, sizeof pb)) {
            uintptr_t probe = 0;
            if (FILE* pf; fopen_s(&pf, pb, "r") == 0 && pf) {
                unsigned long long v = 0; fscanf_s(pf, "%llu", &v); fclose(pf); probe = (uintptr_t)v;
            } else {
                probe = (uintptr_t)_strtoui64(pb, nullptr, 10);
            }
            scan::Cell* probeCell = cells_.Find(probe);
            int len = (int)strlen(b);
            if (!probeCell) {
                len += snprintf(b + len, sizeof b - len, "  PROBE %llx: NOT TRACKED (heap=%d)\n",
                                (unsigned long long)probe, (int)vehScanner_.IsHeapPage(probe));
            } else {
                const scan::Cell& c = *probeCell;
                len += snprintf(b + len, sizeof b - len, "  PROBE %llx: n=%d int=%d flt=%d dec=%d inc=%d chg=%d const=%d min=%.2f max=%.2f\n",
                    (unsigned long long)probe, (int)c.Count(), (int)c.StoredAsInt(), (int)c.StoredAsFloat(),
                    c.Decreases(), c.Increases(), c.Changes(), (int)c.Constant(), c.Min(), c.Max());
                scan::Hit h; scan::Neighbors nb;
                nb.minus1 = cells_.Find(probe - 4);
                nb.plus1  = cells_.Find(probe + 4);
                bool ok = scan::Classify(probe, c, nb, h);
                len += snprintf(b + len, sizeof b - len, "    classify -> ok=%d cat=%d conf=%d | +4 n=%d const=%d max=%.2f\n",
                    (int)ok, (int)h.cat, h.conf, nb.plus1 ? (int)nb.plus1->Count() : -1,
                    nb.plus1 ? (int)nb.plus1->Constant() : -1, nb.plus1 ? nb.plus1->Max() : -1.0);
                // Same trace for stamina (+8) and ammo (+0x10).
                for (uintptr_t d : { (uintptr_t)0x8, (uintptr_t)0x10, (uintptr_t)0x20, (uintptr_t)0x24, (uintptr_t)0x28, (uintptr_t)0x2C, (uintptr_t)0x30 }) {
                    scan::Cell* sc0 = cells_.Find(probe + d);
                    if (!sc0) { len += snprintf(b + len, sizeof b - len, "    +%llx: NOT TRACKED\n", (unsigned long long)d); continue; }
                    const scan::Cell& sc = *sc0;
                    scan::Neighbors sn; sn.plus1 = cells_.Find(probe + d + 4); sn.minus1 = cells_.Find(probe + d - 4);
                    scan::Hit sh; bool sok = scan::Classify(probe + d, sc, sn, sh);
                    len += snprintf(b + len, sizeof b - len, "    +%llx: n=%d int=%d flt=%d dec=%d inc=%d chg=%d min=%.2f max=%.2f step=%.2f -> ok=%d cat=%d conf=%d\n",
                        (unsigned long long)d, (int)sc.Count(), (int)sc.StoredAsInt(), (int)sc.StoredAsFloat(),
                        sc.Decreases(), sc.Increases(), sc.Changes(), sc.Min(), sc.Max(), sc.MaxStep(), (int)sok, (int)sh.cat, sh.conf);
                }
            }
        }
        if (FILE* f; fopen_s(&f, "C:\\Users\\Elyas\\AppData\\Local\\Temp\\offscanner_debug.log", "a") == 0 && f) {
            fputs(b, f); fclose(f);
        }
    }
}

// APPEND_POINT
