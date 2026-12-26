#pragma once
#include <windows.h>
#include <cstdint>
#include <cstring>
#include <new>

// Open-addressed hash map backed by a single VirtualAlloc reservation that is
// committed one block at a time.
// Two reasons this exists instead of std::unordered_map:
//  1. Memory: the table commits only the blocks its keys actually land in, and
//     each entry is smaller than a node-based unordered_map entry.
//  2. Self-exclusion: the whole table lives in one VirtualAlloc block, so
//     excluding that AllocationBase from a memory scan guarantees the scanner
//     never reads its own cells while scanning the process heap.
// Keys 0 and 1 are reserved (empty slot / tombstone) and can never be stored.

template <typename T>
class FlatCellMap {
public:
    static constexpr uintptr_t kEmpty     = 0;
    static constexpr uintptr_t kTombstone = 1;
    static constexpr size_t    kBlockBytes = 2u * 1024u * 1024u;   // commit granularity

    struct Slot {
        uintptr_t key;
        T         value;
    };

    bool Init(size_t capPow2 = 1u << 21) {
        Destroy();
        size_t cap = 1024;
        while (cap < capPow2) cap <<= 1;
        size_t bytes = cap * sizeof(Slot);
        base_ = (Slot*)VirtualAlloc(nullptr, bytes, MEM_RESERVE, PAGE_NOACCESS);
        if (!base_) return false;
        cap_ = cap;
        mask_ = cap - 1;
        committedBits_ = 0;
        // One bit per 2 MB block; the reservation must fit in 64 of them.
        nBlocks_ = (bytes + kBlockBytes - 1) / kBlockBytes;
        if (nBlocks_ > 64) { Destroy(); return false; }
        return true;
    }

    void Destroy() {
        if (base_) VirtualFree(base_, 0, MEM_RELEASE);
        base_ = nullptr;
        cap_ = mask_ = size_ = used_ = committedBits_ = nBlocks_ = 0;
    }

    ~FlatCellMap() { Destroy(); }
    FlatCellMap() = default;
    FlatCellMap(const FlatCellMap&) = delete;
    FlatCellMap& operator=(const FlatCellMap&) = delete;

    uintptr_t AllocBase() const { return reinterpret_cast<uintptr_t>(base_); }
    size_t    ReserveBytes() const { return cap_ * sizeof(Slot); }
    size_t    Size() const { return size_; }
    size_t    Used() const { return used_; }
    size_t    Cap() const { return cap_; }

    // Commit the block that holds slot idx (no-op if already committed).
    bool CommitBlockOf(size_t slotIdx) {
        size_t blockIdx = (slotIdx * sizeof(Slot)) / kBlockBytes;
        if (blockIdx >= nBlocks_) return false;
        if (committedBits_ & (1ull << blockIdx)) return true;
        uint8_t* blockStart = (uint8_t*)base_ + blockIdx * kBlockBytes;
        size_t blockLen = kBlockBytes;
        if (blockStart + blockLen > (uint8_t*)base_ + cap_ * sizeof(Slot))
            blockLen = (uint8_t*)base_ + cap_ * sizeof(Slot) - blockStart;
        if (!VirtualAlloc(blockStart, blockLen, MEM_COMMIT, PAGE_READWRITE)) return false;
        committedBits_ |= (1ull << blockIdx);
        return true;
    }
    bool BlockCommitted(size_t slotIdx) const {
        size_t blockIdx = (slotIdx * sizeof(Slot)) / kBlockBytes;
        return blockIdx < nBlocks_ && (committedBits_ & (1ull << blockIdx)) != 0;
    }

    T* Find(uintptr_t key) {
        if (!base_ || key <= kTombstone) return nullptr;
        size_t idx = Hash(key) & mask_;
        for (;;) {
            // An uncommitted block holds only empty slots: the key is absent.
            if (!BlockCommitted(idx)) return nullptr;
            Slot& s = base_[idx];
            if (s.key == key) return &s.value;
            if (s.key == kEmpty) return nullptr;
            idx = (idx + 1) & mask_;
        }
    }

    // Returns the value slot; inserted=true when a new key was created.
    // Returns nullptr when the load limit is reached.
    T* Insert(uintptr_t key, bool& inserted) {
        inserted = false;
        if (!base_ || key <= kTombstone) return nullptr;
        if ((used_ + 1) * 10 >= cap_ * 7) return nullptr;   // keep load < 70%
        size_t idx = Hash(key) & mask_;
        size_t firstTomb = (size_t)-1;
        for (;;) {
            if (!CommitBlockOf(idx)) return nullptr;
            Slot& s = base_[idx];
            if (s.key == key) return &s.value;
            if (s.key == kTombstone) {
                if (firstTomb == (size_t)-1) firstTomb = idx;
            } else if (s.key == kEmpty) {
                size_t target = (firstTomb != (size_t)-1) ? firstTomb : idx;
                Slot& dst = base_[target];
                bool wasTomb = (dst.key == kTombstone);
                dst.key = key;
                new (&dst.value) T();
                ++size_;
                if (!wasTomb) ++used_;
                inserted = true;
                return &dst.value;
            }
            idx = (idx + 1) & mask_;
        }
    }

    void Erase(uintptr_t key) {
        if (!base_ || key <= kTombstone) return;
        size_t idx = Hash(key) & mask_;
        for (;;) {
            if (!BlockCommitted(idx)) return;
            Slot& s = base_[idx];
            if (s.key == key) { s.key = kTombstone; --size_; return; }
            if (s.key == kEmpty) return;
            idx = (idx + 1) & mask_;
        }
    }

    // Walks only committed blocks (found through VirtualQuery).
    template <typename Fn>
    void ForEachCommitted(Fn&& fn) {
        if (!base_ || committedBits_ == 0) return;
        uintptr_t a = reinterpret_cast<uintptr_t>(base_);
        uintptr_t end = a + cap_ * sizeof(Slot);
        MEMORY_BASIC_INFORMATION mbi{};
        while (a < end && VirtualQuery((LPCVOID)a, &mbi, sizeof mbi) && mbi.State != MEM_FREE) {
            if (mbi.State == MEM_COMMIT) {
                Slot* s = (Slot*)a;
                size_t n = mbi.RegionSize / sizeof(Slot);
                for (size_t i = 0; i < n; ++i) {
                    uintptr_t k = s[i].key;
                    if (k > kTombstone) fn(k, s[i].value);
                }
            }
            a = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
        }
    }

    template <typename Pred>
    size_t EraseIf(Pred&& pred) {
        return EraseIfKey([&](uintptr_t, T& v) { return pred(v); });
    }

    // Same, but the predicate also sees the key (needed to look at neighbours).
    template <typename Pred>
    size_t EraseIfKey(Pred&& pred) {
        size_t removed = 0;
        ForEachCommitted([&](uintptr_t k, T& v) {
            if (pred(k, v)) { Erase(k); ++removed; }
        });
        return removed;
    }

    // Re-hash every live entry into a fresh reservation (clears tombstones).
    bool Rebuild() {
        if (!base_) return true;
        FlatCellMap next;
        if (!next.Init(cap_)) return false;
        bool ins = false;
        ForEachCommitted([&](uintptr_t k, T& v) {
            T* dst = next.Insert(k, ins);
            if (dst) *dst = v;
        });
        if (next.size_ != size_) return false;
        Destroy();
        base_ = next.base_; cap_ = next.cap_; mask_ = next.mask_;
        size_ = next.size_; used_ = next.used_;
        nBlocks_ = next.nBlocks_; committedBits_ = next.committedBits_;
        next.base_ = nullptr;
        return true;
    }

private:
    static size_t Hash(uintptr_t k) {
        k ^= k >> 33;
        k *= 0xff51afd7ed558ccdULL;
        k ^= k >> 33;
        k *= 0xc4ceb9fe1a85ec53ULL;
        k ^= k >> 33;
        return (size_t)k;
    }

    Slot*  base_ = nullptr;
    size_t cap_ = 0, mask_ = 0, size_ = 0, used_ = 0;
    size_t nBlocks_ = 0;
    uint64_t committedBits_ = 0;
};
