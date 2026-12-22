#pragma once
#include "patterns.h"
#include <unordered_map>

struct CalibratedRange {
    float lo;
    float hi;
    int samples;
    bool valid;
};

class Calibrator {
public:
    void Observe(Category cat, double value);
    CalibratedRange Get(Category cat);
    void Reset();

private:
    struct Bucket {
        float minVal = 0;
        float maxVal = 0;
        int count = 0;
        float sum = 0;
    };
    std::unordered_map<int, Bucket> buckets_;
};