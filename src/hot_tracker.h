#pragma once
#include <windows.h>
#include <atomic>
#include <thread>
#include <mutex>
#include <vector>
#include "patterns.h"

struct HotTarget {
    uintptr_t addr;
    Category  category;
    bool      isFloat;
    double    lastValue;
    int       confidence;
};

class HotValueTracker {
public:
    void Start(const std::vector<HotTarget>& targets);
    void Stop();
    void UpdateTargets(const std::vector<HotTarget>& targets);
    std::vector<HotTarget> Snapshot();

private:
    void Worker();

    std::atomic<bool> running_{false};
    std::thread worker_;
    std::mutex mu_;
    std::vector<HotTarget> targets_;
    std::vector<HotTarget> results_;
};