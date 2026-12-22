#pragma once
#include <cstdint>
#include <vector>
#include <functional>
#include "memory.h"

struct PatternMatch {
    uintptr_t addr;
    int confidence;
};

bool CheckViewMatrixBlock(const float* m);
bool CheckPositionBlock(const float* p);
bool CheckIntPairBlock(const int32_t* v);

class PatternScanner {
public:
    std::vector<PatternMatch> ScanViewMatrixPattern(const std::vector<mem::Region>& regions);
    std::vector<PatternMatch> ScanPositionPattern(const std::vector<mem::Region>& regions);
    std::vector<PatternMatch> ScanIntPairPattern(const std::vector<mem::Region>& regions);
    void ScanAllPatterns(const std::vector<mem::Region>& regions,
                         std::function<void(int, const PatternMatch&)> callback);
};