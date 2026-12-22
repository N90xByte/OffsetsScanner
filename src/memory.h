#pragma once
#include <windows.h>
#include <cstdint>
#include <vector>
#include <string>

struct ModuleInfo {
    std::wstring name;
    uintptr_t    base;
    size_t       size;
};

namespace mem {

bool ReadBytes(uintptr_t addr, void* buf, size_t n, size_t* got = nullptr);
bool WriteBytes(uintptr_t addr, const void* buf, size_t n);

std::vector<ModuleInfo> ListModules();
ModuleInfo FindModule(const std::wstring& substr);

struct Region {
    uintptr_t base;
    size_t    size;
    DWORD     protect;
    DWORD     type;
};
std::vector<Region> ListRegions();

HANDLE OpenTargetProcess();
bool   ReadProcess(uintptr_t addr, void* buf, size_t n, size_t* got = nullptr);
bool   WriteProcess(uintptr_t addr, const void* buf, size_t n);

uintptr_t FindExport(uintptr_t moduleBase, const char* name);
uintptr_t GetSectionByName(uintptr_t moduleBase, const char* section, size_t* outSize);

size_t ReadRegionChunked(uintptr_t addr, void* buf, size_t size);

}