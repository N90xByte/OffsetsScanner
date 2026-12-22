#include "veh_trap.h"
#include "patterns.h"
#include <windows.h>

VEHScanner* VEHScanner::instance_ = nullptr;

bool VEHScanner::Install() {
    if (handler_) return true;
    instance_ = this;
    handler_ = AddVectoredExceptionHandler(1, &VEHScanner::VehHandler);
    return handler_ != nullptr;
}

void VEHScanner::Uninstall() {
    if (handler_) {
        RemoveVectoredExceptionHandler(handler_);
        handler_ = nullptr;
    }
    UnwatchAll();
    instance_ = nullptr;
}

void VEHScanner::WatchPage(uintptr_t pageBase) {
    std::lock_guard lk(mu_);
    if (watchedPages_.count(pageBase)) return;
    MEMORY_BASIC_INFORMATION mbi{};
    if (!VirtualQuery((LPCVOID)pageBase, &mbi, sizeof(mbi))) return;
    DWORD oldProtect = 0;
    if (VirtualProtect((LPVOID)pageBase, 0x1000, mbi.Protect | PAGE_GUARD, &oldProtect)) {
        watchedPages_.insert(pageBase);
        originalProtects_[pageBase] = mbi.Protect;
    }
}

void VEHScanner::UnwatchAll() {
    std::lock_guard lk(mu_);
    for (auto p : watchedPages_) {
        DWORD oldProtect = 0;
        DWORD restore = originalProtects_.count(p) ? originalProtects_[p] : PAGE_READWRITE;
        VirtualProtect((LPVOID)p, 0x1000, restore, &oldProtect);
    }
    watchedPages_.clear();
    pageToIPs_.clear();
    originalProtects_.clear();
}

bool VEHScanner::IsTrap(uintptr_t pageBase) {
    std::lock_guard lk(mu_);
    auto it = pageToIPs_.find(pageBase);
    if (it == pageToIPs_.end()) return false;
    return (int)it->second.size() >= kTrapIPThreshold;
}

int VEHScanner::IPCount(uintptr_t pageBase) {
    std::lock_guard lk(mu_);
    auto it = pageToIPs_.find(pageBase);
    if (it == pageToIPs_.end()) return 0;
    return (int)it->second.size();
}

LONG CALLBACK VEHScanner::VehHandler(EXCEPTION_POINTERS* ep) {
    if (!instance_) return EXCEPTION_CONTINUE_SEARCH;
    instance_->HandleException(ep);
    return EXCEPTION_CONTINUE_SEARCH;
}

void VEHScanner::HandleException(EXCEPTION_POINTERS* ep) {
    if (ep->ExceptionRecord->ExceptionCode != STATUS_GUARD_PAGE_VIOLATION) return;

    uintptr_t faultAddr = reinterpret_cast<uintptr_t>(ep->ExceptionRecord->ExceptionInformation[1]);
    uintptr_t pageBase = faultAddr & ~0xFFFull;
    uintptr_t ip = reinterpret_cast<uintptr_t>(ep->ContextRecord->Rip);

    std::lock_guard lk(mu_);
    pageToIPs_[pageBase].insert(ip);

    DWORD oldProtect = 0;
    DWORD restore = originalProtects_.count(pageBase) ? originalProtects_[pageBase] : PAGE_READWRITE;
    VirtualProtect((LPVOID)pageBase, 0x1000, restore | PAGE_GUARD, &oldProtect);
}