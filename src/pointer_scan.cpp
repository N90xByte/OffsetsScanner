#include "pointer_scan.h"
#include "memory.h"
#include "patterns.h"
#include <algorithm>
#include <queue>
#include <unordered_set>

void PointerScanner::Initialize(uintptr_t moduleBase, size_t moduleSize) {
    moduleBase_ = moduleBase;
    moduleSize_ = moduleSize;
    BuildStaticSnapshot();
    initialized_ = true;
}

void PointerScanner::ClearCache() {
    staticSnapshot_.clear();
    initialized_ = false;
}

void PointerScanner::BuildStaticSnapshot() {
    staticSnapshot_.clear();
    if (!moduleBase_) return;

    size_t dataSize = 0;
    uintptr_t dataSec = mem::GetSectionByName(moduleBase_, ".data", &dataSize);
    if (dataSec && dataSize > 8) {
        size_t limit = std::min<size_t>(dataSize, 0x400000);
        size_t got = 0;
        for (uintptr_t p = dataSec; p + 8 <= dataSec + limit; p += 8) {
            uintptr_t v = 0;
            if (mem::ReadProcess(p, &v, 8, &got) && got == 8) {
                if (v > 0x10000 && v < 0x7FFFFFFFFFFF) {
                    staticSnapshot_.push_back({p, v});
                }
            }
        }
    }

    size_t rdataSize = 0;
    uintptr_t rdataSec = mem::GetSectionByName(moduleBase_, ".rdata", &rdataSize);
    if (rdataSec && rdataSize > 8) {
        size_t limit = std::min<size_t>(rdataSize, 0x200000);
        size_t got = 0;
        for (uintptr_t p = rdataSec; p + 8 <= rdataSec + limit; p += 8) {
            uintptr_t v = 0;
            if (mem::ReadProcess(p, &v, 8, &got) && got == 8) {
                if (v > 0x10000 && v < 0x7FFFFFFFFFFF) {
                    staticSnapshot_.push_back({p, v});
                }
            }
        }
    }
}

std::vector<PointerChain> PointerScanner::FindChainsTo(uintptr_t target, int maxChains) {
    std::vector<PointerChain> results;
    if (!initialized_ || !target) return results;

    struct Node {
        uintptr_t addr;
        std::vector<uintptr_t> offsets;
        int hops;
    };

    std::queue<Node> q;
    std::unordered_set<uintptr_t> visited;
    size_t nodeCount = 0;

    for (auto& e : staticSnapshot_) {
        if (e.value <= target && target - e.value < kPointerMaxOffset) {
            PointerChain c;
            c.staticAddr = e.addr;
            c.offsets.push_back(target - e.value);
            c.confidence = 80;
            results.push_back(c);
            if ((int)results.size() >= maxChains) return results;
        }
        if (nodeCount < kMaxBFSNodes) {
            q.push({e.addr, {}, 0});
            nodeCount++;
        }
    }

    while (!q.empty() && (int)results.size() < maxChains && nodeCount < kMaxBFSNodes) {
        Node cur = q.front();
        q.pop();
        if (cur.hops >= kMaxPointerHops) continue;
        if (visited.count(cur.addr)) continue;
        visited.insert(cur.addr);

        uintptr_t val = 0;
        size_t got = 0;
        if (!mem::ReadProcess(cur.addr, &val, 8, &got) || got != 8) continue;
        if (val == 0 || val > 0x7FFFFFFFFFFF) continue;

        if (val <= target && target - val < kPointerMaxOffset) {
            PointerChain c;
            c.staticAddr = cur.addr;
            c.offsets = cur.offsets;
            c.offsets.push_back(target - val);
            c.confidence = std::max(30, 80 - (cur.hops * 12));
            results.push_back(c);
            if ((int)results.size() >= maxChains) return results;
        }

        if (cur.hops < kMaxPointerHops - 1) {
            for (auto& e : staticSnapshot_) {
                if (nodeCount >= kMaxBFSNodes) break;
                if (e.value == cur.addr || (e.value <= cur.addr && cur.addr - e.value < 0x100)) {
                    Node nxt;
                    nxt.addr = e.addr;
                    nxt.offsets = cur.offsets;
                    nxt.offsets.push_back(cur.addr - e.value);
                    nxt.hops = cur.hops + 1;
                    q.push(nxt);
                    nodeCount++;
                }
            }
        }
    }

    std::sort(results.begin(), results.end(),
              [](const PointerChain& a, const PointerChain& b) {
                  return a.confidence > b.confidence;
              });
    if ((int)results.size() > maxChains) results.resize(maxChains);
    return results;
}