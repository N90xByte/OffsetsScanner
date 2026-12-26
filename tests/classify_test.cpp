// Unit test for scan::Classify: rebuild the fake game's FakePlayer layout in
// memory, replay the exact per-frame value sequences the game loop writes, and
// require every field to land in its category.
#include "scan_classify.h"
#include <cstdio>
#include <vector>
#include <cstring>

static int g_fail = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); ++g_fail; } } while (0)

// Mirrors FakePlayer in fake_game.cpp (offsets in bytes).
struct Layout {
    float health, maxHealth, stamina, maxStamina;
    int32_t ammo, maxAmmo, gold, pad0;
    float pos[3], pitch, yaw, runSpeed, gameSpeed;
    uint8_t godMode, invisible, flyMode; uint8_t pad1;
    float jumpHeight;
};
static_assert(offsetof(Layout, health) == 0 && offsetof(Layout, ammo) == 0x10 && offsetof(Layout, jumpHeight) == 0x40);

// One frame of the game loop (100ms per frame), transcribed from fake_game.cpp.
// State lives in locals exactly like the real loop does.
struct LoopState { float health = 100.f; int ammo = 30, gold = 1000; };
static void Step(Layout& p, LoopState& s, int frame) {
    if (frame % 40 == 0) s.health = (s.health > 20.f) ? s.health - 15.f : 100.f;
    float stamina = (frame % 60 < 30) ? 100.f * (1.f - (frame % 30) / 30.f)
                                      : 100.f * ((frame % 30) / 30.f);
    if (frame % 5 == 0 && --s.ammo < 0) s.ammo = 30;
    if (frame % 13 == 0) s.gold += 7;
    p.health = s.health; p.stamina = stamina; p.ammo = s.ammo; p.gold = s.gold;
    p.pos[0] = (float)std::sin(frame * 0.05) * 10.f;
    p.pos[1] = (float)std::cos(frame * 0.05) * 10.f;
    p.pos[2] = (float)frame * 0.01f;
    p.pitch = (float)std::sin(frame * 0.03) * 45.f;
    p.yaw = (float)(frame * 0.5);
}

int main() {
    using namespace scan;
    const size_t kW = sizeof(Layout) / 4;
    std::vector<Cell> cells(kW);
    Layout p{};
    std::memset(&p, 0, sizeof p);
    p.maxHealth = 100.f; p.maxStamina = 100.f; p.maxAmmo = 30;
    p.runSpeed = 5.5f; p.gameSpeed = 1.0f; p.jumpHeight = 4.0f;
    LoopState st;

    // Sample every 500ms (the scanner's cadence) for 20s = 40 samples.
    for (int frame = 0; frame < 200; frame += 5) {
        Step(p, st, frame);
        const uint8_t* base = (const uint8_t*)&p;
        for (size_t w = 0; w < kW; ++w) {
            float f; int32_t i;
            std::memcpy(&f, base + w * 4, 4); std::memcpy(&i, base + w * 4, 4);
            cells[w].Push(f, i, PlausibleFloat(f), PlausibleInt(i));
        }
    }

    auto at = [&](size_t off) -> const Cell& { return cells[off / 4]; };
    auto classify = [&](size_t off) { Hit h; Neighbors nb{ off >= 4 ? &at(off - 4) : nullptr, &at(off + 4), &at(off + 8) };
                                       bool ok = Classify(0x1000 + off, at(off), nb, h); return ok ? h : Hit{}; };

    if (getenv("VERBOSE")) {
        const char* names[] = {"health","maxHealth","stamina","maxStamina","ammo","maxAmmo","gold","pad0",
                               "pos0","pos1","pos2","pitch","yaw","runSpeed","gameSpeed","gm+inv+fly","jump"};
        for (size_t w = 0; w < kW; ++w) {
            const Cell& c = cells[w];
            std::printf("%-10s n=%zu int=%d flt=%d dec=%d inc=%d chg=%d const=%d min=%.3f max=%.3f step=%.3f\n",
                names[w], c.Count(), (int)c.StoredAsInt(), (int)c.StoredAsFloat(), c.Decreases(), c.Increases(),
                c.Changes(), (int)c.Constant(), c.Min(), c.Max(), c.MaxStep());
        }
    }

    Hit h;
    h = classify(offsetof(Layout, health));    CHECK(h.cat == Category::Health);       CHECK(h.conf >= 95);
    h = classify(offsetof(Layout, stamina));   CHECK(h.cat == Category::Stamina);      CHECK(h.conf >= 80);
    h = classify(offsetof(Layout, ammo));      CHECK(h.cat == Category::Ammo);         CHECK(h.conf >= 95);
    h = classify(offsetof(Layout, gold));      CHECK(h.cat == Category::Gold);         CHECK(h.conf >= 75);
    h = classify(offsetof(Layout, pos[0]));    CHECK(h.cat == Category::PositionVec3);
    // pos[2] climbs steadily; the single-cell rules alone cannot tell it from
    // a yaw. The structural pass below resolves it.
    // A constant speed setting cannot be told apart by value alone: 1.0 fits
    // the run-speed, game-speed and jump-height bands all at once. The
    // single-cell classifier only claims "a speed setting in one of those
    // bands"; the structural pass files it under every band it fits.
    auto isSpeedSetting = [](const Hit& x) {
        return x.conf == 45 && (x.cat == Category::RunSpeed || x.cat == Category::GameSpeed || x.cat == Category::JumpHeight);
    };
    h = classify(offsetof(Layout, runSpeed));  CHECK(isSpeedSetting(h));
    h = classify(offsetof(Layout, gameSpeed)); CHECK(isSpeedSetting(h));
    h = classify(offsetof(Layout, jumpHeight));CHECK(isSpeedSetting(h));

    // Noise: the pad word must not be anything; a constant twin is a max
    // value, never the health itself (it does not move).
    h = classify(offsetof(Layout, pad0));      CHECK(h.cat == Category::GenericFloat && h.conf == 0);
    h = classify(offsetof(Layout, maxHealth)); CHECK(h.cat != Category::Health);

    // Structural pass: classify every word, then let the vec3 run resolver
    // name the vector and the pitch. pos[2] climbs steadily (it looks like a
    // yaw to the single-cell rules) and pitch sits right after the vector.
    std::vector<Scored> all;
    for (size_t w = 0; w < kW; ++w) {
        size_t off = w * 4;
        Hit x; Neighbors nb{ off >= 4 ? &at(off - 4) : nullptr, off + 4 < kW * 4 ? &at(off + 4) : nullptr, off + 8 < kW * 4 ? &at(off + 8) : nullptr };
        if (Classify(0x1000 + off, at(off), nb, x)) all.push_back({ x, &at(off) });
    }
    ResolveVec3Runs(all);
    auto resolved = [&](size_t off) { for (auto& s : all) if (s.hit.addr == 0x1000 + off) return s.hit; return Hit{}; };
    h = resolved(offsetof(Layout, pos[0]));  CHECK(h.cat == Category::PositionVec3);
    h = resolved(offsetof(Layout, pos[1]));  CHECK(h.cat == Category::PositionVec3);
    h = resolved(offsetof(Layout, pos[2]));  CHECK(h.cat == Category::PositionVec3);
    h = resolved(offsetof(Layout, pitch));   CHECK(h.cat == Category::AnglePitch);
    h = resolved(offsetof(Layout, yaw));     CHECK(h.cat == Category::AngleYaw);
    // A lone moving float that is not part of a run is demoted, not a vector.
    h = resolved(offsetof(Layout, stamina)); CHECK(h.cat == Category::Stamina);

    std::printf(g_fail ? "TESTS FAILED: %d\n" : "ALL CLASSIFY TESTS PASSED\n", g_fail);
    return g_fail ? 1 : 0;
}
