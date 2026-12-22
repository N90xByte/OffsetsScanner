#include "hot_tracker.h"
#include "memory.h"
#include <algorithm>
#include <cmath>

void HotValueTracker::Start(const std::vector<HotTarget>& targets) {
    if (running_.exchange(true)) {
        UpdateTargets(targets);
        return;
    }
    {
        std::lock_guard lk(mu_);
        targets_ = targets;
        results_ = targets;
    }
    worker_ = std::thread(&HotValueTracker::Worker, this);
}

void HotValueTracker::Stop() {
    if (!running_.exchange(false)) return;
    if (worker_.joinable()) worker_.join();
}

void HotValueTracker::UpdateTargets(const std::vector<HotTarget>& targets) {
    std::lock_guard lk(mu_);
    targets_ = targets;
}

std::vector<HotTarget> HotValueTracker::Snapshot() {
    std::lock_guard lk(mu_);
    return results_;
}

void HotValueTracker::Worker() {
    Sleep(1000);
    while (running_.load()) {
        std::vector<HotTarget> localTargets;
        {
            std::lock_guard lk(mu_);
            localTargets = targets_;
        }

        std::vector<HotTarget> updated = localTargets;
        for (size_t i = 0; i < updated.size(); ++i) {
            auto& t = updated[i];
            if (t.isFloat) {
                float v = 0.0f;
                size_t got = 0;
                if (mem::ReadProcess(t.addr, &v, 4, &got) && got == 4) {
                    if (std::fabs((double)v - t.lastValue) > 0.01) {
                        t.confidence = std::min(100, t.confidence + 2);
                        t.lastValue = (double)v;
                    }
                }
            } else {
                int32_t v = 0;
                size_t got = 0;
                if (mem::ReadProcess(t.addr, &v, 4, &got) && got == 4) {
                    if ((double)v != t.lastValue) {
                        t.confidence = std::min(100, t.confidence + 2);
                        t.lastValue = (double)v;
                    }
                }
            }
        }

        {
            std::lock_guard lk(mu_);
            results_ = std::move(updated);
        }

        for (int s = 0; s < (int)(kHotTrackerMs / 20) && running_.load(); ++s) {
            Sleep(20);
        }
    }
}