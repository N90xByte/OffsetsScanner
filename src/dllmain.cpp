#include <windows.h>
#include "scanner.h"
#include "output.h"

static Scanner* g_scanner = nullptr;
static HANDLE   g_thread  = nullptr;

static DWORD WINAPI MainThread(LPVOID) {
    Sleep(1500);

    g_scanner = new Scanner();
    g_scanner->Start();

    while (true) {
        Sleep(3000);
        auto snap = g_scanner->Snapshot();
        WriteOffsetsFile(snap);

        if (snap.allFounded) {
            MessageBoxW(nullptr,
                        L"All Founded — Bunny.\n"
                        L"Please Goto %LOCALAPPDATA%\\<proc>_offsets.txt Folder It's Writed.",
                        L"Offsets Scanner", MB_OK | MB_ICONINFORMATION);
            g_scanner->Stop();
            delete g_scanner;
            g_scanner = nullptr;
            return 0;
        }
    }
}

extern "C" __declspec(dllexport) BOOL Initialize() { return TRUE; }

extern "C" __declspec(dllexport) void Shutdown() {
    if (g_scanner) {
        g_scanner->Stop();
        delete g_scanner;
        g_scanner = nullptr;
    }
}

extern "C" __declspec(dllexport) int GetStatus() {
    if (!g_scanner) return 0;
    auto snap = g_scanner->Snapshot();
    return snap.cycleCount;
}

BOOL APIENTRY DllMain(HMODULE hMod, DWORD reason, LPVOID) {
    switch (reason) {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(hMod);
        g_thread = CreateThread(nullptr, 0, MainThread, nullptr, 0, nullptr);
        break;
    case DLL_PROCESS_DETACH:
        // The worker thread may still be running; do not join or free scanner
        // state under the loader lock — signal stop and let MainThread clean up.
        if (g_scanner) g_scanner->Stop();
        if (g_thread) { CloseHandle(g_thread); g_thread = nullptr; }
        break;
    }
    return TRUE;
}