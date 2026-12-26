#pragma once
#include "scan_core.h"
#include "patterns.h"

namespace scan {

// One classified hit: where it is, what it looks like, how sure we are.
struct Hit {
    uintptr_t addr = 0;
    Category  cat = Category::GenericFloat;
    int       conf = 0;        // 0..100
    double    value = 0.0;
    bool      isInt = false;
};

struct Neighbors {
    const Cell* minus1 = nullptr;   // addr - 4
    const Cell* plus1  = nullptr;   // addr + 4
    const Cell* plus2  = nullptr;   // addr + 8
};

inline bool SameFloat(float a, float b) { return std::abs(a - b) <= kEpsilon; }

// A "twin" is a neighbour that is constant across all its samples and whose
// value is at least the cell's own maximum. That is what max-health looks
// like next to health, and max-ammo next to ammo.
inline bool IsConstantTwin(const Cell* n, double cellMax) {
    return n && n->Count() >= 3 && n->Constant() && n->Max() >= cellMax - kEpsilon;
}

// Classify one cell given its neighbours. Returns false if the cell is not
// interesting (noise, filler, never changed).
inline bool Classify(uintptr_t addr, const Cell& c, const Neighbors& nb, Hit& out) {
    if (c.Count() < 3) return false;                       // need a few samples to say anything
    bool intLike = c.StoredAsInt();
    bool floatStored = c.StoredAsFloat();
    if (!intLike && !floatStored) return false;            // ambiguous / junk word: skip
    int dec = c.Decreases(), inc = c.Increases(), chg = c.Changes();
    bool constant = c.Constant();
    double mx = c.Max(), mn = c.Min(), step = c.MaxStep();
    bool inHealth = mx <= kHealthRange.hi && mn >= 0.0f && mn < mx;
    bool twinMinus1 = IsConstantTwin(nb.minus1, mx);
    bool twinPlus1  = IsConstantTwin(nb.plus1, mx);

    out = Hit{}; out.addr = addr; out.value = c.Newest(); out.isInt = intLike;

    // ---- Stamina: float that changes on (nearly) every sample and moves
    //      both up and down, with a constant twin (max stamina) next to it.
    //      Checked before Health: health holds its value between hits, so it
    //      changes on far fewer samples than there are samples.
    if (!intLike && chg >= (int)c.Count() - 2 && dec >= 1 && inc >= 1 && mx <= kStaminaRange.hi
        && mn >= 0.0 && step <= 100.0 && (twinMinus1 || twinPlus1)) {
        out.cat = Category::Stamina; out.conf = 90; return true;
    }
    // ---- Health: float that mostly drops and never rises much (a heal or a
    //      respawn wrap is allowed), holds between hits, with a constant twin.
    //      The drop may lie outside the recent window (the player simply was
    //      not hit in the last few seconds), so the lifetime counters count too.
    if (!intLike && (dec >= 1 || c.LifeDecreases() >= 1) && (dec > inc || c.LifeDecreases() > c.LifeIncreases())
        && (chg < (int)c.Count() - 1 || c.LifeChanges() < c.samples - 1) && inHealth && (twinMinus1 || twinPlus1)) {
        out.cat = Category::Health; out.conf = 95; return true;
    }
    // ---- Health without a twin: a float that mostly drops in the health
    //      band and holds between hits (a position that happens to sit in
    //      the band changes on every sample).
    if (!intLike && (dec >= 2 || c.LifeDecreases() >= 2) && (dec > inc || c.LifeDecreases() > c.LifeIncreases())
        && (chg < (int)c.Count() - 1 || c.LifeChanges() < c.samples - 1) && inHealth && step >= 1.0) {
        out.cat = Category::Health; out.conf = 70; return true;
    }
    // ---- Ammo: integer that drops and (optionally) wraps back up to a ceiling.
    if (intLike && dec >= 1 && inc <= 1 && mx <= (float)kAmmoRange.hi && mn >= 0.0f) {
        out.cat = Category::Ammo; out.conf = twinMinus1 || twinPlus1 ? 95 : 75; return true;
    }
    // ---- Gold: integer that only rises.
    if (intLike && inc >= 1 && dec == 0 && mx >= 1.0f && mx <= (float)kGoldRange.hi) {
        out.cat = Category::Gold; out.conf = inc >= 2 ? 90 : 75; return true;
    }
    // ---- Angle (yaw): a float that rises on (nearly) every sample with a
    //      steady step (frame-driven) and may wrap. Not a position: a
    //      position component moves both ways; yaw only ever climbs.
    if (!intLike && chg >= (int)c.Count() - 2 && inc >= (int)c.Count() - 2 && step > 0.0 && step < 100.0) {
        out.cat = Category::AngleYaw; out.conf = 85; return true;
    }
    // ---- Position component: changes every cycle, never integer, small steps.
    if (!intLike && chg >= (int)c.Count() - 2 && step > 0.0 && step < 1000.0
        && std::abs(mx) < kPositionRange.hi) {
        out.cat = Category::PositionVec3; out.conf = 85; return true;
    }
    // ---- Stamina without a twin: oscillates inside a modest band.
    if (!intLike && dec >= 1 && inc >= 1 && mx <= kStaminaRange.hi
        && mn >= 0.0 && step <= 60.0) {
        out.cat = Category::Stamina; out.conf = 70; return true;
    }
    // ---- Constant, plausible floats: candidates for speeds and settings.
    if (constant) {
        // A constant is only a setting if it was stored as a float in a
        // recognisable band. Zero is ambiguous (int 0 == 0.0f) and is never a
        // candidate: almost every struct is full of zero padding.
        if (!floatStored || intLike || mx == 0.0) return false;
        // A constant that caps a moving neighbour is that neighbour's max
        // (max health, max stamina, max ammo), not a speed setting.
        if ((nb.minus1 && !nb.minus1->Constant() && nb.minus1->Count() >= 3 && nb.minus1->Max() <= mx + kEpsilon)
         || (nb.plus1  && !nb.plus1->Constant()  && nb.plus1->Count()  >= 3 && nb.plus1->Max()  <= mx + kEpsilon)) return false;
        // The value bands overlap (1.0 is a run speed, a game speed and a jump
        // height); the value alone cannot pick one, so the caller spreads a
        // constant over every band it fits and ranks them all low.
        out.cat = Category::RunSpeed; out.conf = 45;
        return mx >= kRunSpeedRange.lo && mx <= kRunSpeedRange.hi
            || mx >= kGameSpeedRange.lo && mx <= kGameSpeedRange.hi
            || mx >= kJumpRange.lo && mx <= kJumpRange.hi;
    }
    // ---- Rising float.
    if (!intLike && inc >= 2 && dec == 0) { out.cat = Category::IncreaseFloat; out.conf = 60; return true; }
    // ---- Falling integer.
    if (intLike && dec >= 2 && inc == 0) { out.cat = Category::DecreaseInt; out.conf = 60; return true; }
    return false;
}

// A hit together with the cell it came from, for the structural pass.
struct Scored { Hit hit; const Cell* cell; };

// Structural pass over hits sorted by address. A vec3 is a run of three
// adjacent moving floats (+0, +4, +8) and the view pitch sits right after it
// (+0xC). The single-cell rules cannot see the run: a steadily climbing axis
// looks like a yaw, and a pitch looks like a position component. This pass
// marks every member of such a run as a position component, names the lone
// moving float in the pitch band after it the pitch, and demotes every other
// moving float: a moving float without two moving neighbours is not a vector.
inline void ResolveVec3Runs(std::vector<Scored>& hits) {
    auto moving = [](const Scored& s) {
        return s.hit.cat == Category::PositionVec3 || s.hit.cat == Category::AngleYaw;
    };
    std::vector<char> inRun(hits.size(), 0);
    for (size_t i = 0; i + 2 < hits.size(); ++i) {
        if (!moving(hits[i]) || hits[i + 1].hit.addr != hits[i].hit.addr + 4 || !moving(hits[i + 1])
            || hits[i + 2].hit.addr != hits[i].hit.addr + 8 || !moving(hits[i + 2])) continue;
        hits[i].hit.cat = Category::PositionVec3;     hits[i].hit.conf = 85;
        hits[i + 1].hit.cat = Category::PositionVec3; hits[i + 1].hit.conf = 85;
        hits[i + 2].hit.cat = Category::PositionVec3; hits[i + 2].hit.conf = 85;
        inRun[i] = inRun[i + 1] = inRun[i + 2] = 1;
        // Pitch: a fourth moving float at +0xC, inside +-90. (Yaw follows at
        // +0x10 in most structs; it is outside the pitch band or it wraps.)
        if (i + 3 < hits.size() && hits[i + 3].hit.addr == hits[i].hit.addr + 12 && moving(hits[i + 3])) {
            const Cell& pc = *hits[i + 3].cell;
            if (pc.Max() <= kAnglePitch.hi && pc.Min() >= kAnglePitch.lo && pc.Max() - pc.Min() > 0.5) {
                hits[i + 3].hit.cat = Category::AnglePitch;
                hits[i + 3].hit.conf = 85;
                inRun[i + 3] = 1;
            }
        }
        i += 2;
    }
    for (size_t i = 0; i < hits.size(); ++i) {
        if (inRun[i]) continue;
        // Ints are never an angle: an ammo counter swings just like a pitch.
        if (hits[i].hit.isInt) continue;
        const Cell& pc = *hits[i].cell;
        // A lone moving float that swings both ways across zero inside +-90
        // (a pitch looks up and down; a stamina bar only ever stays positive)
        // and is not part of a 3-float vec3 run is a pitch whose vec3 sits
        // elsewhere in the struct.
        if (pc.Max() <= kAnglePitch.hi && pc.Min() >= kAnglePitch.lo && pc.Min() < -0.5f
            && pc.Max() - pc.Min() > 0.5 && pc.Increases() > 0 && pc.Decreases() > 0
            && hits[i].hit.cat != Category::AngleYaw) {
            hits[i].hit.cat = Category::AnglePitch;
            hits[i].hit.conf = 70;
            continue;
        }
        if (hits[i].hit.cat != Category::PositionVec3) continue;
        if (!inRun[i]) {
            hits[i].hit.cat = Category::GenericFloat;
            hits[i].hit.conf = 40;
        }
    }
}

}   // namespace scan
