#pragma once
#include <windows.h>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <mutex>

class VEHScanner {
public:
    bool Install();
    void Uninstall();
    void WatchPage(uintptr_t pageBase);
    void UnwatchAll();
    bool IsTrap(uintptr_t pageBase);
    int  IPCount(uintptr_t pageBase);

private:
    static LONG CALLBACK VehHandler(EXCEPTION_POINTERS* ep);
    void HandleException(EXCEPTION_POINTERS* ep);

    static VEHScanner* instance_;
    PVOID handler_ = nullptr;
    std::mutex mu_;
    std::unordered_map<uintptr_t, std::unordered_set<uintptr_t>> pageToIPs_;
    std::unordered_map<uintptr_t, DWORD> originalProtects_;
    std::unordered_set<uintptr_t> watchedPages_;
};