#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <mutex>
#include "patterns.h"

struct CEHint {
    Category  category;
    uintptr_t absolute;
    int       confidence;
};

class CEEngine {
public:
    bool Detect();
    bool IsAvailable() const { return available_; }
    void RequestHelp(DWORD pid, uintptr_t mainModuleBase);
    std::vector<CEHint> ReadResults();
    void Cleanup();

private:
    bool available_ = false;
    std::wstring luaScriptPath_;
    std::wstring resultFilePath_;
    std::mutex mu_;
};