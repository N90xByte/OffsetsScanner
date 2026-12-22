#include "ce_engine.h"
#include <shlobj.h>
#include <fstream>
#include <sstream>
#include <tlhelp32.h>
#include <algorithm>
#include <cwchar>

static std::wstring TempDir() {
    wchar_t* base = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &base)))
        return L"";
    std::wstring dir = base;
    CoTaskMemFree(base);
    return dir + L"\\Temp";
}

static std::string WideToUtf8(const std::wstring& ws) {
    if (ws.empty()) return {};
    int len = WideCharToMultiByte(CP_UTF8, 0, ws.data(), (int)ws.size(), nullptr, 0, nullptr, nullptr);
    if (len <= 0) return {};
    std::string out(len, 0);
    WideCharToMultiByte(CP_UTF8, 0, ws.data(), (int)ws.size(), out.data(), len, nullptr, nullptr);
    return out;
}

static bool ProcessExists(const wchar_t* exeName) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    bool found = false;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, exeName) == 0) {
                found = true;
                break;
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return found;
}

bool CEEngine::Detect() {
    std::lock_guard lk(mu_);
    available_ = ProcessExists(L"cheatengine-x86_64.exe") ||
                 ProcessExists(L"cheatengine-x86_64-SSE4-AVX2.exe") ||
                 ProcessExists(L"Cheat Engine.exe") ||
                 ProcessExists(L"cheatengine.exe");
    return available_;
}

void CEEngine::RequestHelp(DWORD pid, uintptr_t mainModuleBase) {
    if (!available_) return;
    auto dir = TempDir();
    if (dir.empty()) return;

    luaScriptPath_ = dir + L"\\offscanner_ce_help.lua";
    resultFilePath_ = dir + L"\\offscanner_ce_result.txt";

    std::ofstream f(luaScriptPath_, std::ios::binary | std::ios::trunc);
    if (!f) return;

    std::string resultPathUtf8 = WideToUtf8(resultFilePath_);

    f << "-- OffScanner CE helper script\n";
    f << "-- Generated automatically. Run in Cheat Engine via Table -> Run Script.\n";
    f << "-- Target PID: " << pid << "\n";
    f << "-- Module base: 0x" << std::hex << mainModuleBase << std::dec << "\n\n";
    f << "local pid = " << pid << "\n";
    f << "if not openProcess(pid) then\n";
    f << "  print('OffScanner: failed to open process')\n";
    f << "  return\n";
    f << "end\n\n";
    f << "local resultPath = [[" << resultPathUtf8 << "]]\n";
    f << "local out = io.open(resultPath, 'w')\n";
    f << "if not out then\n";
    f << "  print('OffScanner: cannot write result file')\n";
    f << "  return\n";
    f << "end\n\n";
    f << "out:write('# OffScanner CE help result\\n')\n";
    f << "out:write('# pid=' .. pid .. '\\n')\n\n";

    f << "-- Health scan: 4-byte float in [1, 2000]\n";
    f << "local healthResults = AOBScan('00 00 00 00 00 00 00 00', '+W')\n";
    f << "if healthResults then\n";
    f << "  local count = 0\n";
    f << "  for i = 0, healthResults.Count - 1 do\n";
    f << "    local addr = tonumber(healthResults[i], 16)\n";
    f << "    local v = readFloat(addr)\n";
    f << "    if v and v >= 1.0 and v <= 2000.0 then\n";
    f << "      out:write('health = 0x' .. string.format('%X', addr) .. '\\n')\n";
    f << "      count = count + 1\n";
    f << "      if count >= 10 then break end\n";
    f << "    end\n";
    f << "  end\n";
    f << "  healthResults.destroy()\n";
    f << "end\n\n";

    f << "out:write('# done\\n')\n";
    f << "out:close()\n";
    f << "print('OffScanner: result written to ' .. resultPath)\n";
    f.close();
}

std::vector<CEHint> CEEngine::ReadResults() {
    std::vector<CEHint> out;
    if (!available_ || resultFilePath_.empty()) return out;

    std::ifstream f(resultFilePath_, std::ios::binary);
    if (!f) return out;

    std::string line;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;
        auto eq = line.find('=');
        if (eq == std::string::npos) continue;

        std::string key = line.substr(0, eq);
        std::string val = line.substr(eq + 1);
        while (!key.empty() && (key.back() == ' ' || key.back() == '\t')) key.pop_back();
        while (!val.empty() && (val.front() == ' ' || val.front() == '\t')) val.erase(val.begin());

        if (val.size() > 2 && val[0] == '0' && (val[1] == 'x' || val[1] == 'X')) {
            uintptr_t addr = 0;
            std::stringstream ss;
            ss << std::hex << val.substr(2);
            ss >> addr;
            if (addr == 0) continue;

            CEHint h;
            h.absolute = addr;
            h.confidence = kCEConfidenceBonus;
            if (key == "health") h.category = Category::Health;
            else if (key == "ammo") h.category = Category::Ammo;
            else if (key == "stamina") h.category = Category::Stamina;
            else if (key == "gold") h.category = Category::Gold;
            else continue;
            out.push_back(h);
        }
    }
    return out;
}

void CEEngine::Cleanup() {
    if (!luaScriptPath_.empty()) {
        DeleteFileW(luaScriptPath_.c_str());
    }
}