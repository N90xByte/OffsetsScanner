#pragma once
#include <cstdint>
#include <vector>

struct PointerChain {
    uintptr_t staticAddr = 0;
    std::vector<uintptr_t> offsets;
    int confidence = 0;
};

class PointerScanner {
public:
    void Initialize(uintptr_t moduleBase, size_t moduleSize);
    std::vector<PointerChain> FindChainsTo(uintptr_t target, int maxChains = 8);
    void ClearCache();
    bool Initialized() const { return initialized_; }

private:
    struct SnapshotEntry {
        uintptr_t addr;
        uintptr_t value;
    };
    void BuildStaticSnapshot();

    uintptr_t moduleBase_ = 0;
    size_t    moduleSize_ = 0;
    std::vector<SnapshotEntry> staticSnapshot_;
    bool initialized_ = false;
};