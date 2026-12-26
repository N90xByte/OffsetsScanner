#include "veh_trap.h"
#include "patterns.h"
#include <cstdio>
#include <cstdlib>

std::atomic<VEHScanner*> VEHScanner::instance_{nullptr};

bool VEHScanner::Install() {
    if (handler_) return true;
    instance_.store(this);
    handler_ = AddVectoredExceptionHandler(1, &VEHScanner::VehHandler);
    if (!handler_) instance_.store(nullptr);
    return handler_ != nullptr;
}

void VEHScanner::Uninstall() {
    rearming_.store(false);
    if (rearmer_.joinable()) rearmer_.join();
    UnwatchAll();
    if (handler_) {
        RemoveVectoredExceptionHandler(handler_);
        handler_ = nullptr;
    }
    instance_.store(nullptr);
}

int VEHScanner::FindPage(uintptr_t pageBase) const {
    for (size_t i = 0; i < kMaxPages; ++i)
        if (slots_[i].page.load() == pageBase) return (int)i;
    return -1;
}

void VEHScanner::RefreshHeapRanges() {
    // Snapshot the allocation bases that belong to this process's heaps.
    // Guarding a heap page makes every allocator touch on it fault; the
    // allocator is not written to tolerate that, and the heap corrupts.
    // HeapLock is only safe here, once, at scanner start - never per cycle.
    std::lock_guard lk(mu_);
    heapBases_.clear();
    HANDLE heaps[64];
    int n = GetProcessHeaps(64, heaps);
    for (int i = 0; i < n; ++i) {
        PROCESS_HEAP_ENTRY e{};
        e.lpData = nullptr;
        if (!HeapLock(heaps[i])) continue;
        while (HeapWalk(heaps[i], &e)) {
            if (!(e.wFlags & PROCESS_HEAP_ENTRY_BUSY)) continue;
            MEMORY_BASIC_INFORMATION mbi{};
            if (VirtualQuery(e.lpData, &mbi, sizeof(mbi)))
                heapBases_.push_back((uintptr_t)mbi.AllocationBase);
        }
        HeapUnlock(heaps[i]);
    }
    std::sort(heapBases_.begin(), heapBases_.end());
    heapBases_.erase(std::unique(heapBases_.begin(), heapBases_.end()), heapBases_.end());
    if (GetEnvironmentVariableA("OFFSCAN_DEBUG", nullptr, 0)) {
        char b[4096]; int len = snprintf(b, sizeof b, "heapBases(%zu):", heapBases_.size());
        for (size_t i = 0; i < heapBases_.size() && len < 3800; ++i)
            len += snprintf(b + len, sizeof b - len, " %llx", (unsigned long long)heapBases_[i]);
        len += snprintf(b + len, sizeof b - len, "\n");
        if (FILE* f; fopen_s(&f, "C:\\Users\\Elyas\\AppData\\Local\\Temp\\offscanner_debug.log", "a") == 0 && f) { fputs(b, f); fclose(f); }
    }
}

bool VEHScanner::IsHeapPage(uintptr_t pageBase) {
    MEMORY_BASIC_INFORMATION mbi{};
    if (!VirtualQuery((LPCVOID)pageBase, &mbi, sizeof(mbi))) return true;   // unknown -> refuse to arm
    uintptr_t base = (uintptr_t)mbi.AllocationBase;
    std::lock_guard lk(mu_);
    return std::binary_search(heapBases_.begin(), heapBases_.end(), base);
}

bool VEHScanner::WatchPage(uintptr_t pageBase) {
    if (!handler_ && !Install()) return false;
    MEMORY_BASIC_INFORMATION mbi{};
    if (!VirtualQuery((LPCVOID)pageBase, &mbi, sizeof(mbi))) return false;
    if (mbi.State != MEM_COMMIT || (mbi.Protect & PAGE_GUARD)) return false;
    if (IsHeapPage(pageBase)) return false;
    {
    std::lock_guard lk(mu_);
    if (FindPage(pageBase) >= 0) return false;
    DWORD oldProtect = 0;
    if (!VirtualProtect((LPVOID)pageBase, 0x1000, mbi.Protect | PAGE_GUARD, &oldProtect)) return false;
    for (auto& s : slots_) {
        uintptr_t expected = 0;
        if (s.page.compare_exchange_strong(expected, pageBase)) {
            s.protect.store(mbi.Protect);
            s.ipCount.store(0);
            break;
        }
    }
    }
    // Start the re-arm thread outside mu_: it takes mu_ itself.
    bool expected = false;
    if (rearming_.compare_exchange_strong(expected, true) && !rearmer_.joinable()) {
        rearmer_ = std::thread(&VEHScanner::RearmWorker, this);
    }
    return true;
}

void VEHScanner::UnwatchAll() {
    rearming_.store(false);
    if (rearmer_.joinable()) rearmer_.join();
    std::lock_guard lk(mu_);
    for (auto& s : slots_) {
        uintptr_t p = s.page.load();
        if (!p) continue;
        MEMORY_BASIC_INFORMATION mbi{};
        if (VirtualQuery((LPCVOID)p, &mbi, sizeof(mbi)) && (mbi.Protect & PAGE_GUARD)) {
            DWORD old = 0;
            VirtualProtect((LPVOID)p, 0x1000, s.protect.load(), &old);
        }
    }
    DrainQueue();
    for (auto& s : slots_) s.page.store(0);
}

void VEHScanner::DrainQueue() {
    // Fold pending (page, ip) records from the lock-free ring into the
    // per-page IP sets. Caller holds mu_; the handler never takes it, so this
    // is the only writer of slots_[].ips.
    for (;;) {
        uint32_t idx = drainPos_.fetch_add(1);
        if (idx >= queueHead_.load()) { drainPos_.store(idx); break; }
        uintptr_t page = queuePages_[idx % kMaxQueue].load();
        uintptr_t ip   = queueIPs_[idx % kMaxQueue].load();
        int slot = FindPage(page);
        if (slot < 0) continue;
        auto& s = slots_[slot];
        uint32_t n = s.ipCount.load();
        for (uint32_t i = 0; i < n && i < kMaxIPs; ++i)
            if (s.ips[i].load() == ip) goto next;
        if (n < kMaxIPs) {
            s.ips[n].store(ip);
            s.ipCount.store(n + 1);
        }
        next:;
    }
}

int VEHScanner::IPCount(uintptr_t pageBase) {
    std::lock_guard lk(mu_);
    DrainQueue();
    int slot = FindPage(pageBase);
    return slot < 0 ? 0 : (int)slots_[slot].ipCount.load();
}

bool VEHScanner::IsTrap(uintptr_t pageBase) {
    return IPCount(pageBase) >= kTrapIPThreshold;
}

LONG CALLBACK VEHScanner::VehHandler(EXCEPTION_POINTERS* ep) {
    VEHScanner* self = instance_.load(std::memory_order_acquire);
    if (!self) return EXCEPTION_CONTINUE_SEARCH;
    return self->HandleException(ep);
}

LONG VEHScanner::HandleException(EXCEPTION_POINTERS* ep) {
    if (ep->ExceptionRecord->ExceptionCode != STATUS_GUARD_PAGE_VIOLATION)
        return EXCEPTION_CONTINUE_SEARCH;
    uintptr_t page = static_cast<uintptr_t>(ep->ExceptionRecord->ExceptionInformation[1]) & ~0xFFFull;
    uintptr_t ip   = static_cast<uintptr_t>(ep->ContextRecord->Rip);

    // Lock-free membership test: a slot is published only after its page is
    // guarded, and is cleared only after the guard is removed.
    bool ours = false;
    for (size_t i = 0; i < kMaxPages; ++i)
        if (slots_[i].page.load(std::memory_order_acquire) == page) { ours = true; break; }
    if (!ours) return EXCEPTION_CONTINUE_SEARCH;

    uint32_t idx = queueHead_.fetch_add(1, std::memory_order_relaxed);
    queueIPs_[idx % kMaxQueue].store(ip, std::memory_order_relaxed);
    queuePages_[idx % kMaxQueue].store(page, std::memory_order_release);

    // The kernel already dropped PAGE_GUARD for this page; the faulting access
    // has not executed yet. Let it run. The re-arm thread restores the guard
    // afterwards.
    return EXCEPTION_CONTINUE_EXECUTION;
}

void VEHScanner::RearmWorker() {
    while (rearming_.load()) {
        Sleep(kRearmIntervalMs);
        std::lock_guard lk(mu_);
        DrainQueue();
        for (auto& s : slots_) {
            uintptr_t p = s.page.load();
            if (!p) continue;
            MEMORY_BASIC_INFORMATION mbi{};
            if (!VirtualQuery((LPCVOID)p, &mbi, sizeof(mbi))) continue;
            if (mbi.Protect & PAGE_GUARD) continue;
            DWORD old = 0;
            VirtualProtect((LPVOID)p, 0x1000, s.protect.load() | PAGE_GUARD, &old);
        }
    }
}
