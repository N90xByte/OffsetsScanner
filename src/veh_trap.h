#pragma once
#include <windows.h>
#include <cstdint>
#include <thread>
#include <atomic>
#include <mutex>
#include <vector>
#include <algorithm>

// Guard-page profiler. Answers "does the engine actually touch this address?"
// by making the page a guard page for a short window and recording the
// instruction pointers that fault on it.
//
// Threading rules, learned the hard way:
//  * The VEH handler runs on whatever thread faults, possibly while that
//    thread holds other locks. It must therefore be lock-free: no mutex, no
//    heap allocation. It only publishes into fixed-size lock-free slots.
//  * PAGE_GUARD is one-shot: the kernel clears it on the first access. To see
//    more than one access, the page must be re-armed from OUTSIDE the handler.
//    Re-arming inside the handler either spins (CONTINUE_EXECUTION re-trips on
//    the same instruction) or kills the process (CONTINUE_SEARCH with no one
//    left to handle it).
class VEHScanner {
public:
    bool Install();
    void Uninstall();
    void RefreshHeapRanges();            // call once at scanner start
    bool WatchPage(uintptr_t pageBase);
    void UnwatchAll();
    bool IsTrap(uintptr_t pageBase);
    int  IPCount(uintptr_t pageBase);
    bool IsHeapPage(uintptr_t pageBase);   // true if the page belongs to a process-heap segment

private:
    static constexpr size_t kMaxPages  = 64;   // watched pages at once
    static constexpr size_t kMaxIPs    = 32;   // distinct IPs recorded per page
    static constexpr size_t kMaxQueue  = 256;  // pending (page, ip) records

    struct PageSlot {
        std::atomic<uintptr_t> page{0};        // 0 = unused
        std::atomic<DWORD>     protect{0};     // original protection, for re-arm
        std::atomic<uint32_t>  ipCount{0};
        std::atomic<uintptr_t> ips[kMaxIPs];
    };

    static LONG CALLBACK VehHandler(EXCEPTION_POINTERS* ep);
    LONG HandleException(EXCEPTION_POINTERS* ep);
    void RearmWorker();
    void DrainQueue();
    int  FindPage(uintptr_t pageBase) const;   // caller holds mu_

    static std::atomic<VEHScanner*> instance_;

    PVOID               handler_ = nullptr;
    mutable std::mutex  mu_;                   // guards the slow path only, never taken by the handler
    std::vector<uintptr_t> heapBases_;         // sorted unique AllocationBase of every process-heap segment
    PageSlot            slots_[kMaxPages];
    std::atomic<uint32_t> queueHead_{0};       // handler writes, worker reads
    std::atomic<uint32_t> drainPos_{0};
    std::atomic<uintptr_t> queuePages_[kMaxQueue];
    std::atomic<uintptr_t> queueIPs_[kMaxQueue];
    std::thread         rearmer_;
    std::atomic<bool>   rearming_{false};
};
