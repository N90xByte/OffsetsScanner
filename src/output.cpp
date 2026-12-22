#include "output.h"
#include <shlobj.h>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cmath>

static std::string WideToUtf8(const std::wstring& ws) {
    if (ws.empty()) return {};
    int len = WideCharToMultiByte(CP_UTF8, 0, ws.data(), (int)ws.size(), nullptr, 0, nullptr, nullptr);
    if (len <= 0) return {};
    std::string out(len, 0);
    WideCharToMultiByte(CP_UTF8, 0, ws.data(), (int)ws.size(), out.data(), len, nullptr, nullptr);
    return out;
}

std::wstring OffsetsFilePath(const std::wstring& procName) {
    wchar_t* base = nullptr;
    if (FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &base)))
        return L"";
    std::wstring dir = base;
    CoTaskMemFree(base);

    std::wstring stem = procName;
    auto dot = stem.rfind(L'.');
    if (dot != std::wstring::npos) stem = stem.substr(0, dot);

    return dir + L"\\" + stem + L"_offsets.txt";
}

static const char* CategoryName(Category c) {
    switch (c) {
        case Category::Health:        return "health";
        case Category::Stamina:       return "stamina";
        case Category::Ammo:          return "ammo";
        case Category::Gold:          return "gold";
        case Category::DecreaseInt:   return "decrease_int";
        case Category::IncreaseFloat: return "increase_float";
        case Category::PositionVec3:  return "position_vec3";
        case Category::ViewMatrix:    return "view_matrix";
        case Category::AnglePitch:    return "angle_pitch";
        case Category::AngleYaw:      return "angle_yaw";
        case Category::NoReload:      return "no_reload";
        case Category::NoRecoil:      return "no_recoil";
        case Category::RunSpeed:      return "run_speed";
        case Category::GameSpeed:     return "game_speed";
        case Category::GodMode:       return "god_mode";
        case Category::FlyMode:       return "fly_mode";
        case Category::JumpHeight:    return "jump_height";
        case Category::Invisible:     return "invisible";
        case Category::Stealth:       return "stealth";
        case Category::NoFog:         return "no_fog";
        case Category::NoGrass:       return "no_grass";
        case Category::EnemyESP:      return "enemy_esp";
        case Category::GenericFloat:  return "generic_float";
        case Category::GenericInt:    return "generic_int";
    }
    return "unknown";
}

static std::string fmtValue(const Candidate& c) {
    std::ostringstream os;
    if (c.isFloat) {
        os << std::fixed << std::setprecision(2) << c.lastValue;
    } else {
        os << (long long)std::llround(c.lastValue);
    }
    return os.str();
}

static std::string fmtCategory(const Category& cat, const CategoryBucket& bucket) {
    std::ostringstream os;
    os << CategoryName(cat) << " offset = ";

    std::vector<Candidate> v;
    for (auto& c : bucket.candidates) {
        if (c.confidence >= kMinConfidenceWrite) v.push_back(c);
    }
    if (v.empty()) {
        os << "(none)\n";
        return os.str();
    }

    if (v.front().confidence >= kSingleWinnerConf) {
        os << "0x" << std::hex << std::uppercase << v.front().offset
           << std::dec << " /" << v.front().confidence << "%"
           << " (val=" << fmtValue(v.front()) << ")"
           << "  # " << v.front().note << "\n";
        if (v.size() > 1 && v[1].confidence >= 80 && !v[1].isTrap) {
            os << "  # runner-up: 0x" << std::hex << std::uppercase << v[1].offset
               << std::dec << " /" << v[1].confidence << "%"
               << " (val=" << fmtValue(v[1]) << ")\n";
        }
        return os.str();
    }

    int n = std::min<int>(3, (int)v.size());
    for (int i = 0; i < n; ++i) {
        if (i) os << " , ";
        os << "0x" << std::hex << std::uppercase << v[i].offset
           << std::dec << " /" << v[i].confidence << "%"
           << " (val=" << fmtValue(v[i]) << ")";
    }
    os << "\n";
    return os.str();
}

void WriteOffsetsFile(const ScanResult& r) {
    auto path = OffsetsFilePath(r.processName);
    if (path.empty()) return;

    std::ostringstream out;
    out << "# OffScanner dump\n";
    out << "# process: ";
    out << WideToUtf8(r.processName) << "\n";
    out << "# module base: 0x" << std::hex << std::uppercase << r.mainModuleBase << std::dec << "\n";
    out << "# cycles: " << r.cycleCount << "\n";
    out << "# elapsed: " << (GetTickCount() - r.startedAt) << " ms\n";
    out << "# all_founded: " << (r.allFounded ? "true" : "false") << "\n";
    out << "# ce_available: " << (r.ceAvailable ? "true" : "false") << "\n\n";

    const Category order[] = {
        Category::Health, Category::Stamina, Category::Ammo, Category::Gold,
        Category::DecreaseInt, Category::IncreaseFloat,
        Category::PositionVec3, Category::ViewMatrix,
        Category::AnglePitch, Category::AngleYaw,
        Category::NoReload, Category::NoRecoil,
        Category::RunSpeed, Category::GameSpeed,
        Category::GodMode, Category::FlyMode, Category::JumpHeight,
        Category::Invisible, Category::Stealth,
        Category::NoFog, Category::NoGrass, Category::EnemyESP,
        Category::GenericFloat, Category::GenericInt
    };

    for (auto cat : order) {
        auto it = r.buckets.find(cat);
        if (it == r.buckets.end()) {
            out << CategoryName(cat) << " offset = (none)\n";
            continue;
        }
        out << fmtCategory(cat, it->second);
    }

    std::wstring tmp = path + L".tmp";
    std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
    if (!f) return;
    f << out.str();
    f.close();
    MoveFileExW(tmp.c_str(), path.c_str(),
                MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
}