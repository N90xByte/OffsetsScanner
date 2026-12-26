#pragma once
#include <cstdint>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <vector>
#include <array>
#include <cstddef>

// Core of the scanner: per-address sample history and classification.
// Pure data + pure functions, no Windows calls, so it is unit-testable.

namespace scan {

inline constexpr size_t kHistory = 8;       // samples kept per cell
inline constexpr float  kEpsilon = 1e-6f;   // "same value" threshold for floats

inline bool PlausibleFloat(float f) {
    if (f != f) return false;                              // NaN
    uint32_t u; std::memcpy(&u, &f, 4);
    if ((u & 0x7F800000u) == 0x7F800000u) return false;    // inf
    float a = std::abs(f);
    return a >= 1e-4f && a < 1e7f;                         // not denormal junk, not pointer-ish
}
inline bool PlausibleInt(int32_t v) {
    // Small-ish, non-negative ints. A float stored in an int slot
    // (1.0f == 0x3F800000 == 1065353216) is out of this range by design.
    // Zero is excluded on purpose: 0 and 0.0f share a bit pattern.
    return v > 0 && v < 100000000;
}

// One tracked 32-bit word. Lifetime counters (dec/inc/chg, min/max/maxStep)
// cover the whole life of the cell; the ring keeps only the last kHistory
// values so the classifier can look at the recent shape.
struct Cell {
    float    lastF = 0.0f;
    int32_t  lastI = 0;
    int      samples = 0;        // how many cycles this cell has been seen
    int      misses = 0;         // consecutive cycles this address was not seen
    int      dec = 0, inc = 0, chg = 0;
    float    mn = 1e30f, mx = -1e30f, maxStep = 0.0f;
    float    prev = 0.0f;
    bool     everFloat = false;  // at least one sample was a plausible float
    bool     everInt   = false;  // at least one sample was a plausible int
    bool     allInt = true, allFloat = true;
    std::array<float, kHistory> hist{};
    int      head = 0;           // number of samples written (ring index = head % kHistory)

    void Push(float f, int32_t i, bool plausibleF, bool plausibleI) {
        lastF = f; lastI = i;
        bool isInt = plausibleI && !plausibleF;
        bool ambiguous = !plausibleF && !plausibleI;
        // Numeric value, never raw bits: an int 29 read as float is a
        // denormal ~1e-44 and would make every int cell look like zero.
        float v = isInt ? (float)i : f;
        hist[head % kHistory] = v;
        if (samples > 0) {
            float d = v - prev;
            if (d > kEpsilon)          { ++inc; ++chg; }
            else if (d < -kEpsilon)    { ++dec; ++chg; }
            // Parenthesised: windows.h may define max/min as macros.
            maxStep = (std::max)(maxStep, std::abs(d));
        }
        if (v < mn) mn = v;
        if (v > mx) mx = v;
        prev = v;
        ++head; ++samples;
        everFloat |= plausibleF;
        everInt   |= plausibleI;
        if (!ambiguous) { allInt &= isInt; allFloat &= !isInt; }
    }
    size_t Count() const { return (size_t)(head < (int)kHistory ? head : kHistory); }
    double At(size_t i) const {           // i = 0 is the oldest kept sample
        size_t n = Count();
        size_t start = (head % kHistory + kHistory - n) % kHistory;
        return hist[(start + i) % kHistory];
    }
    double Newest() const { return Count() ? At(Count() - 1) : 0.0; }
    double Oldest() const { return Count() ? At(0) : 0.0; }
    bool  IsIntLike() const {             // every kept sample was an exact integer
        size_t n = Count(); if (n == 0) return false;
        for (size_t i = 0; i < n; ++i) {
            double v = At(i);
            if (std::abs(v - std::round(v)) > kEpsilon) return false;
        }
        return true;
    }
    bool  StoredAsInt()   const { return samples > 0 && allInt; }
    bool  StoredAsFloat() const { return samples > 0 && allFloat; }
    // Window statistics: over the last kHistory samples, which is the scale
    // the classification rules are written on (e.g. "changed on every sample
    // but one"). The lifetime counters below are the long-term witness.
    int   Changes()   const { size_t n = Count(); int c = 0; for (size_t i = 1; i < n; ++i) if (std::abs(At(i) - At(i - 1)) > kEpsilon) ++c; return c; }
    int   Decreases() const { size_t n = Count(); int c = 0; for (size_t i = 1; i < n; ++i) if (At(i) < At(i - 1) - kEpsilon) ++c; return c; }
    int   Increases() const { size_t n = Count(); int c = 0; for (size_t i = 1; i < n; ++i) if (At(i) > At(i - 1) + kEpsilon) ++c; return c; }
    bool  Constant()  const { return Count() >= 2 && Changes() == 0; }
    // Lifetime counters (never reset).
    int   LifeChanges()   const { return chg; }
    int   LifeDecreases() const { return dec; }
    int   LifeIncreases() const { return inc; }
    double Min() const { return (double)mn; }
    double Max() const { return (double)mx; }
    double MaxStep() const { return (double)maxStep; }
};

}   // namespace scan
