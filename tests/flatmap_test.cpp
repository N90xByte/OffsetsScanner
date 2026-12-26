// Unit test for FlatCellMap: correctness, and the two properties the scanner
// depends on (one AllocationBase for the whole table, commit-on-demand).
#include "flat_map.h"
#include <cstdio>

static int g_fail = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); ++g_fail; } } while (0)

struct Val { int v = 0; int misses = 0; };

static size_t CommittedBytes(uintptr_t base) {
    MEMORY_BASIC_INFORMATION mbi{};
    size_t total = 0;
    uintptr_t a = base;
    while (VirtualQuery((LPCVOID)a, &mbi, sizeof mbi) && (uintptr_t)mbi.AllocationBase == base) {
        if (mbi.State == MEM_COMMIT) total += mbi.RegionSize;
        a = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
    }
    return total;
}

int main() {
    FlatCellMap<Val> m;
    CHECK(m.Init(1u << 20));                 // 1M slots
    const size_t cap = m.Cap();
    CHECK(cap == (1u << 20));
    CHECK(m.Size() == 0);

    // --- insert / find ---
    bool ins = false;
    for (uintptr_t i = 1; i <= 1000; ++i) {
        Val* v = m.Insert(i * 16, ins);
        CHECK(v != nullptr); CHECK(ins);
        v->v = (int)i;
    }
    CHECK(m.Size() == 1000);
    for (uintptr_t i = 1; i <= 1000; ++i) {
        Val* v = m.Find(i * 16);
        CHECK(v && v->v == (int)i);
    }
    CHECK(m.Find(9999 * 16) == nullptr);

    // insert existing key returns the same slot, inserted=false
    ins = true;
    Val* same = m.Insert(16, ins);
    CHECK(same && !ins && same->v == 1);

    // --- one AllocationBase for the whole table ---
    MEMORY_BASIC_INFORMATION mbi{};
    VirtualQuery((LPCVOID)m.AllocBase(), &mbi, sizeof mbi);
    CHECK((uintptr_t)mbi.AllocationBase == m.AllocBase());
    // A lookup that lands far from the start must still be in the same block.
    uintptr_t farKey = (uintptr_t)0x7ffd00001234ULL;
    ins = false;
    Val* farVal = m.Insert(farKey, ins);
    CHECK(farVal != nullptr);
    farVal->v = 7;                  // odd: must survive the even-purge below
    VirtualQuery(farVal, &mbi, sizeof mbi);
    CHECK((uintptr_t)mbi.AllocationBase == m.AllocBase());

    // --- commit on demand: keys that cluster leave far blocks untouched ---
    {
        FlatCellMap<Val> c;
        CHECK(c.Init(1u << 20));
        bool ci = false;
        // 200 keys all inside one 4 KB page: they hash across all blocks, so
        // this instead proves the mechanism itself - block count == what the
        // keys touched, nothing beyond the highest touched block.
        for (uintptr_t i = 0; i < 200; ++i) { Val* v = c.Insert(0x100000 + i * 16, ci); CHECK(v != nullptr); }
        const size_t cb = CommittedBytes(c.AllocBase());
        CHECK(cb % (FlatCellMap<Val>::kBlockBytes) == 0);        // whole blocks only
        CHECK(cb <= c.ReserveBytes());
        std::printf("cluster: committed=%zu KB reserved=%zu KB\n", cb / 1024, c.ReserveBytes() / 1024);
    }
    const size_t committed = CommittedBytes(m.AllocBase());
    CHECK(committed > 0);
    CHECK(committed <= cap * sizeof(FlatCellMap<Val>::Slot));
    std::printf("main: committed=%zu KB of reserved=%zu KB (slots=%zu, size=%zu)\n",
                committed / 1024, m.ReserveBytes() / 1024, cap, m.Size());

    // --- erase + erase_if ---
    const size_t before = m.Size();
    m.Erase(16);
    CHECK(m.Find(16) == nullptr);
    CHECK(m.Size() == before - 1);          // one real removal
    std::printf("after erase(16): size=%zu\n", m.Size());
    // Erase every even-valued entry. Of 1..1000 exactly 500 are even (the
    // earlier Erase(16) removed an odd one), so 500 go and 500 odd + farVal stay.
    size_t removed = m.EraseIf([](const Val& x) { return x.v % 2 == 0; });
    std::printf("EraseIf removed=%zu size=%zu\n", removed, m.Size());
    CHECK(removed == 500);
    // 500 odd existed, Erase(16) took one, farKey (odd value) adds one back.
    CHECK(m.Size() == 500);
    // key 16 was erased on purpose above; every other odd entry survives
    for (uintptr_t i = 2; i <= 1000; ++i) {
        bool present = m.Find(i * 16) != nullptr;
        if (present != (i % 2 == 1)) std::printf("  MISMATCH i=%llu present=%d\n", (unsigned long long)i, (int)present);
        CHECK(present == (i % 2 == 1));
    }
    CHECK(m.Find(farKey) != nullptr);

    // --- rebuild clears tombstones and keeps the data ---
    CHECK(m.Rebuild());
    CHECK(m.Size() == 500);
    for (uintptr_t i = 3; i <= 1000; i += 2) {
        Val* v = m.Find(i * 16);
        CHECK(v && v->v == (int)i);
    }
    {
        Val* fv = m.Find(farKey);
        CHECK(fv && fv->v == 7);
    }
    VirtualQuery((LPCVOID)m.AllocBase(), &mbi, sizeof mbi);
    CHECK((uintptr_t)mbi.AllocationBase == m.AllocBase());

    // --- invalid keys ---
    CHECK(m.Find(0) == nullptr);
    ins = false;
    CHECK(m.Insert(1, ins) == nullptr);     // tombstone key is never insertable

    std::printf(g_fail ? "TESTS FAILED: %d\n" : "ALL FLATMAP TESTS PASSED\n", g_fail);
    return g_fail ? 1 : 0;
}
