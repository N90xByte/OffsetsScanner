#include "pattern.h"
#include "memory.h"
#include "patterns.h"
#include <cmath>
#include <algorithm>

bool CheckViewMatrixBlock(const float* m) {
    float r0 = m[0]*m[4] + m[1]*m[5] + m[2]*m[6];
    float r1 = m[0]*m[8] + m[1]*m[9] + m[2]*m[10];
    float r2 = m[4]*m[8] + m[5]*m[9] + m[6]*m[10];
    if (std::fabs(r0) > 0.05f || std::fabs(r1) > 0.05f || std::fabs(r2) > 0.05f) return false;
    float len0 = std::sqrt(m[0]*m[0] + m[1]*m[1] + m[2]*m[2]);
    float len1 = std::sqrt(m[4]*m[4] + m[5]*m[5] + m[6]*m[6]);
    float len2 = std::sqrt(m[8]*m[8] + m[9]*m[9] + m[10]*m[10]);
    if (std::fabs(len0 - 1.0f) > 0.05f) return false;
    if (std::fabs(len1 - 1.0f) > 0.05f) return false;
    if (std::fabs(len2 - 1.0f) > 0.05f) return false;
    float det = m[0] * (m[5]*m[10] - m[6]*m[9])
              - m[1] * (m[4]*m[10] - m[6]*m[8])
              + m[2] * (m[4]*m[9]  - m[5]*m[8]);
    if (det < 0.95f || det > 1.05f) return false;
    return true;
}

bool CheckPositionBlock(const float* p) {
    if (!std::isfinite(p[0]) || !std::isfinite(p[1]) || !std::isfinite(p[2])) return false;
    if (std::fabs(p[0]) > 100000.0f || std::fabs(p[1]) > 100000.0f || std::fabs(p[2]) > 100000.0f) return false;
    if (std::fabs(p[0]) < 0.1f && std::fabs(p[1]) < 0.1f && std::fabs(p[2]) < 0.1f) return false;
    return true;
}

bool CheckIntPairBlock(const int32_t* v) {
    if (v[0] < kAmmoRange.lo || v[0] > kAmmoRange.hi) return false;
    if (v[1] < v[0] || v[1] > kAmmoRange.hi) return false;
    return true;
}

std::vector<PatternMatch> PatternScanner::ScanViewMatrixPattern(
    const std::vector<mem::Region>& regions) {
    std::vector<PatternMatch> out;
    for (auto& r : regions) {
        size_t chunk = std::min<size_t>(r.size, kMaxRegionScanBytes);
        std::vector<uint8_t> buf(chunk);
        size_t got = mem::ReadRegionChunked(r.base, buf.data(), chunk);
        if (got < 64) continue;
        for (size_t off = 0; off + 64 <= got; off += 4) {
            const float* m = reinterpret_cast<const float*>(buf.data() + off);
            if (CheckViewMatrixBlock(m)) {
                PatternMatch pm;
                pm.addr = r.base + off;
                pm.confidence = 85;
                out.push_back(pm);
                if (out.size() >= kMaxCandidatesPerCategory) return out;
            }
        }
    }
    return out;
}

std::vector<PatternMatch> PatternScanner::ScanPositionPattern(
    const std::vector<mem::Region>& regions) {
    std::vector<PatternMatch> out;
    for (auto& r : regions) {
        size_t chunk = std::min<size_t>(r.size, kMaxRegionScanBytes);
        std::vector<uint8_t> buf(chunk);
        size_t got = mem::ReadRegionChunked(r.base, buf.data(), chunk);
        if (got < 12) continue;
        for (size_t off = 0; off + 12 <= got; off += 4) {
            const float* p = reinterpret_cast<const float*>(buf.data() + off);
            if (CheckPositionBlock(p)) {
                PatternMatch pm;
                pm.addr = r.base + off;
                pm.confidence = 40;
                out.push_back(pm);
                if (out.size() >= kMaxCandidatesPerCategory) return out;
            }
        }
    }
    return out;
}

std::vector<PatternMatch> PatternScanner::ScanIntPairPattern(
    const std::vector<mem::Region>& regions) {
    std::vector<PatternMatch> out;
    for (auto& r : regions) {
        size_t chunk = std::min<size_t>(r.size, kMaxRegionScanBytes);
        std::vector<uint8_t> buf(chunk);
        size_t got = mem::ReadRegionChunked(r.base, buf.data(), chunk);
        if (got < 8) continue;
        for (size_t off = 0; off + 8 <= got; off += 4) {
            const int32_t* v = reinterpret_cast<const int32_t*>(buf.data() + off);
            if (CheckIntPairBlock(v)) {
                PatternMatch pm;
                pm.addr = r.base + off;
                pm.confidence = 50;
                out.push_back(pm);
                if (out.size() >= kMaxCandidatesPerCategory) return out;
            }
        }
    }
    return out;
}

void PatternScanner::ScanAllPatterns(const std::vector<mem::Region>& regions,
                                     std::function<void(int, const PatternMatch&)> callback) {
    for (auto& r : regions) {
        size_t chunk = std::min<size_t>(r.size, kMaxRegionScanBytes);
        std::vector<uint8_t> buf(chunk);
        size_t got = mem::ReadRegionChunked(r.base, buf.data(), chunk);
        if (got < 64) continue;
        for (size_t off = 0; off + 64 <= got; off += 4) {
            const float* m = reinterpret_cast<const float*>(buf.data() + off);
            if (CheckViewMatrixBlock(m)) {
                PatternMatch pm{r.base + off, 85};
                callback(0, pm);
            }
        }
        for (size_t off = 0; off + 12 <= got; off += 4) {
            const float* p = reinterpret_cast<const float*>(buf.data() + off);
            if (CheckPositionBlock(p)) {
                PatternMatch pm{r.base + off, 40};
                callback(1, pm);
            }
        }
        for (size_t off = 0; off + 8 <= got; off += 4) {
            const int32_t* v = reinterpret_cast<const int32_t*>(buf.data() + off);
            if (CheckIntPairBlock(v)) {
                PatternMatch pm{r.base + off, 50};
                callback(2, pm);
            }
        }
    }
}