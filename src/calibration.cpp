#include "calibration.h"
#include <algorithm>
#include <cmath>

void Calibrator::Observe(Category cat, double value) {
    int key = (int)cat;
    auto& b = buckets_[key];
    float v = (float)value;
    if (b.count == 0) {
        b.minVal = b.maxVal = v;
    } else {
        b.minVal = std::min(b.minVal, v);
        b.maxVal = std::max(b.maxVal, v);
    }
    b.count++;
    b.sum += v;
}

CalibratedRange Calibrator::Get(Category cat) {
    int key = (int)cat;
    auto it = buckets_.find(key);
    if (it == buckets_.end() || it->second.count < kCalibrationCycles) {
        return {0, 0, 0, false};
    }
    auto& b = it->second;
    float margin = (b.maxVal - b.minVal) * 0.2f;
    if (margin < 1.0f) margin = 1.0f;
    return {b.minVal - margin, b.maxVal + margin, b.count, true};
}

void Calibrator::Reset() {
    buckets_.clear();
}