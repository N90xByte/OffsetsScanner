#include "memory.h"
#include "patterns.h"
#include <tlhelp32.h>
#include <psapi.h>
#include <cstring>

namespace mem {

static HANDLE g_self = nullptr;

HANDLE OpenTargetProcess() {
    if (!g_self) g_self = GetCurrentProcess();
    return g_self;
}

bool ReadBytes(uintptr_t addr, void* buf, size_t n, size_t* got) {
    SIZE_T r = 0;
    if (!ReadProcessMemory(OpenTargetProcess(), (LPCVOID)addr, buf, n, &r)) {
        if (got) *got = r;
        return false;
    }
    if (got) *got = r;
    return r == n;
}

bool ReadProcess(uintptr_t addr, void* buf, size_t n, size_t* got) {
    return ReadBytes(addr, buf, n, got);
}

bool WriteProcess(uintptr_t addr, const void* buf, size_t n) {
    SIZE_T w = 0;
    return WriteProcessMemory(OpenTargetProcess(), (LPVOID)addr, buf, n, &w) && w == n;
}

std::vector<ModuleInfo> ListModules() {
    std::vector<ModuleInfo> out;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32,
                                           GetCurrentProcessId());
    if (snap == INVALID_HANDLE_VALUE) return out;

    MODULEENTRY32W me{};
    me.dwSize = sizeof(me);
    if (Module32FirstW(snap, &me)) {
        do {
            ModuleInfo m;
            m.name = me.szModule;
            m.base = reinterpret_cast<uintptr_t>(me.modBaseAddr);
            m.size = me.modBaseSize;
            out.push_back(std::move(m));
        } while (Module32NextW(snap, &me));
    }
    CloseHandle(snap);
    return out;
}

ModuleInfo FindModule(const std::wstring& substr) {
    auto mods = ListModules();
    for (auto& m : mods) {
        if (m.name.find(substr) != std::wstring::npos) return m;
    }
    return {};
}

std::vector<Region> ListRegions() {
    std::vector<Region> out;
    MEMORY_BASIC_INFORMATION mbi{};
    uintptr_t addr = 0;
    HANDLE h = OpenTargetProcess();
    while (VirtualQueryEx(h, (LPCVOID)addr, &mbi, sizeof(mbi))) {
        Region r;
        r.base = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
        r.size = mbi.RegionSize;
        r.protect = mbi.Protect;
        r.type = mbi.Type;
        out.push_back(r);
        uintptr_t next = r.base + r.size;
        if (next <= addr) break;
        addr = next;
    }
    return out;
}

uintptr_t FindExport(uintptr_t moduleBase, const char* name) {
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(moduleBase);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>((uintptr_t)dos + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE) return 0;
    auto* expDir = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (!expDir->Size) return 0;
    auto* exp = reinterpret_cast<IMAGE_EXPORT_DIRECTORY*>(moduleBase + expDir->VirtualAddress);
    auto* names = reinterpret_cast<uint32_t*>(moduleBase + exp->AddressOfNames);
    auto* funcs = reinterpret_cast<uint32_t*>(moduleBase + exp->AddressOfFunctions);
    auto* ords  = reinterpret_cast<uint16_t*>(moduleBase + exp->AddressOfNameOrdinals);
    for (uint32_t i = 0; i < exp->NumberOfNames; ++i) {
        auto* nm = reinterpret_cast<const char*>(moduleBase + names[i]);
        if (std::strcmp(nm, name) == 0) {
            return moduleBase + funcs[ords[i]];
        }
    }
    return 0;
}

uintptr_t GetSectionByName(uintptr_t moduleBase, const char* section, size_t* outSize) {
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(moduleBase);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return 0;
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>((uintptr_t)dos + dos->e_lfanew);
    auto* sec = IMAGE_FIRST_SECTION(nt);
    for (uint16_t i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
        char nm[9]{}; std::memcpy(nm, sec->Name, 8);
        if (std::strcmp(nm, section) == 0) {
            if (outSize) *outSize = sec->Misc.VirtualSize;
            return moduleBase + sec->VirtualAddress;
        }
    }
    return 0;
}

std::vector<OwnedRegion> OwnedRegionTable() {
    std::vector<OwnedRegion> out;
    MEMORY_BASIC_INFORMATION mbi{};
    uintptr_t addr = 0;
    HANDLE h = OpenTargetProcess();
    while (VirtualQueryEx(h, (LPCVOID)addr, &mbi, sizeof(mbi))) {
        if (mbi.State == MEM_COMMIT) {
            OwnedRegion r;
            r.base      = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
            r.size      = mbi.RegionSize;
            r.protect   = mbi.Protect;
            r.type      = mbi.Type;
            r.allocBase = reinterpret_cast<uintptr_t>(mbi.AllocationBase);
            out.push_back(r);
        }
        uintptr_t next = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
        if (next <= addr) break;
        addr = next;
    }
    return out;
}

size_t ReadRegionChunked(uintptr_t addr, void* buf, size_t size) {
    size_t total = 0;
    uint8_t* out = reinterpret_cast<uint8_t*>(buf);
    while (total < size) {
        size_t chunk = (size - total > kReadChunk) ? kReadChunk : (size - total);
        SIZE_T got = 0;
        if (ReadProcessMemory(OpenTargetProcess(),
                              (LPCVOID)(addr + total),
                              out + total, chunk, &got) && got == chunk) {
            total += chunk;
        } else {
            std::memset(out + total, 0, chunk);
            total += chunk;
        }
    }
    return total;
}

}