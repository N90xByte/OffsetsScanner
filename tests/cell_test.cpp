// Unit test for scan::Cell: feed it the exact value sequences the fake game
// produces and assert the statistics the classifier will rely on.
#include "scan_core.h"
#include <cstdio>
#include <limits>

static int g_fail = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); ++g_fail; } } while (0)

static scan::Cell Make(const float* seq, size_t n, bool isInt) {
    scan::Cell c;
    for (size_t i = 0; i < n; ++i) {
        int32_t iv = (int32_t)seq[i];
        c.Push(seq[i], iv, scan::PlausibleFloat(seq[i]), isInt && scan::PlausibleInt(iv));
    }
    return c;
}

int main() {
    using namespace scan;

    // health in the simulator: 100 for 40 frames, then -15 each 4s.
    const float health[] = { 100,100,100,85,85,70,55,40 };
    Cell h = Make(health, 8, false);
    CHECK(h.Count() == 8);
    CHECK(h.Changes() == 4);        // 100->85, 85->70, 70->55, 55->40
    CHECK(h.Decreases() == 4);
    CHECK(h.Increases() == 0);
    CHECK(!h.Constant());
    CHECK(h.Max() == 100.f);

    // maxHealth: constant twin next to health.
    const float mx[] = { 100,100,100,100,100 };
    Cell m = Make(mx, 5, false);
    CHECK(m.Constant());
    CHECK(m.Changes() == 0);

    // ammo: int decreasing with a wrap-around reset to 30.
    const float ammo[] = { 30,29,28,27,26,25,24,30,29,28 };
    Cell a = Make(ammo, 10, true);
    // The window holds the last 8 (28,27,26,25,24,30,29,28): 6 drops, 1 wrap.
    CHECK(a.Decreases() == 6);
    CHECK(a.Increases() == 1);        // the wrap 24 -> 30
    CHECK(a.Changes() == 7);          // 7 steps inside an 8-sample window
    // The lifetime saw the whole sequence.
    CHECK(a.LifeDecreases() == 8);
    CHECK(a.LifeIncreases() == 1);
    CHECK(a.LifeChanges() == 9);
    CHECK(a.IsIntLike());

    // gold: int strictly increasing by 7.
    const float gold[] = { 1000,1007,1014,1021 };
    Cell g = Make(gold, 4, true);
    CHECK(g.Increases() == 3);
    CHECK(g.Decreases() == 0);
    CHECK(g.IsIntLike());

    // position component: changes every sample.
    const float pos[] = { 1.5f, 1.7f, 2.1f, 2.0f, 2.9f };
    Cell p = Make(pos, 5, false);
    CHECK(p.Changes() == 4);
    CHECK(!p.IsIntLike());

    // NaN filler must never be plausible.
    const float nan = nanf("");
    CHECK(!PlausibleFloat(nan));
    CHECK(!PlausibleFloat(std::numeric_limits<float>::infinity()));
    CHECK(!PlausibleFloat(0.0f));
    CHECK(PlausibleFloat(100.f));
    // A float bit-pattern read as int is not a plausible int.
    uint32_t bits; float one = 1.0f; std::memcpy(&bits, &one, 4);
    CHECK(!PlausibleInt((int32_t)bits));
    CHECK(PlausibleInt(30));

    // Ring wrap: more than kHistory samples, oldest fall off.
    // 15 samples pushed, 8 kept: 8..15
    const float seq[] = { 1,2,3,4,5,6,7,8,9,10,11,12,13,14,15 };
    Cell r = Make(seq, 15, true);
    CHECK(r.Count() == kHistory);
    CHECK(r.Oldest() == 8.f);
    CHECK(r.Newest() == 15.f);
    // Lifetime counters outlive the window: 14 changes over 15 samples,
    // while the window only ever shows 7.
    CHECK(r.LifeChanges() == 14);
    CHECK(r.Changes() == (int)kHistory - 1);

    std::printf(g_fail ? "TESTS FAILED: %d\n" : "ALL CELL TESTS PASSED (%d checks failed)\n", g_fail);
    return g_fail ? 1 : 0;
}
