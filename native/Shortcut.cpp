#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstring>
#include "Overlay.h"

namespace {
using RegisterInternalCall = void (__cdecl *)(const char*, void*);

// Versões do jogo aceitas. A EA App 1.69 tem o código cifrado no disco: a função de registro
// é a mesma da Steam (outro endereço e outros deslocamentos das duas chamadas) e só fica
// legível depois de o jogo decifrar, por isso a conferência tenta por até 10 s.
struct GameBuild { DWORD stamp, registerRva, tableRva; BYTE call1[4], call2[4]; };
constexpr GameBuild Builds[] = {
    {0x52DEC247, 0x00A82550, 0x00DF436C, {0xCB, 0x2A, 0x00, 0x00}, {0x2A, 0x5B, 0xFC, 0xFF}},   // Steam 1.67 (TS3W.exe)
    {0x6707155C, 0x00A82570, 0x00E4E3FC, {0xDB, 0x2A, 0x00, 0x00}, {0x5A, 0x5B, 0xFC, 0xFF}},   // EA App 1.69 (TS3.exe)
};
constexpr int BadgeKey = 'B';

const GameBuild* SupportedExecutable(const BYTE* base) {
    const auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE) return nullptr;
    const auto pe = reinterpret_cast<const IMAGE_NT_HEADERS32*>(base + dos->e_lfanew);
    if (pe->Signature != IMAGE_NT_SIGNATURE || pe->FileHeader.Machine != IMAGE_FILE_MACHINE_I386) return nullptr;
    for (const auto& build : Builds) {
        if (pe->FileHeader.TimeDateStamp != build.stamp ||
            pe->OptionalHeader.SizeOfImage < build.tableRva + sizeof(void*))
            continue;
        BYTE prologue[] = {
            0xE8, 0, 0, 0, 0, 0x8B, 0x44, 0x24, 0x08, 0x8B,
            0x4C, 0x24, 0x04, 0x6A, 0x00, 0x50, 0x51, 0xE8, 0, 0, 0, 0
        };
        std::memcpy(prologue + 1, build.call1, 4);
        std::memcpy(prologue + 18, build.call2, 4);
        for (int tries = 0; tries < 200; ++tries) {
            if (std::memcmp(base + build.registerRva, prologue, sizeof(prologue)) == 0)
                return &build;
            Sleep(50);
        }
    }
    return nullptr;
}
volatile LONG pending;

bool Down(int key) {
    return (GetAsyncKeyState(key) & 0x8000) != 0;
}

int __cdecl ConsumeShortcut() {
    return InterlockedExchange(&pending, 0) ? 1 : 0;
}

DWORD WINAPI WatchShortcut(void*) {
    HMODULE pinned;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                            reinterpret_cast<LPCWSTR>(&WatchShortcut), &pinned))
        return 0;

    auto base = reinterpret_cast<const BYTE*>(GetModuleHandleW(nullptr));
    const GameBuild* build = SupportedExecutable(base);
    if (!build) {
        OutputDebugStringW(L"Ts3Conquistas: unsupported executable.");
        return 0;
    }

    auto table = reinterpret_cast<void* const volatile*>(base + build->tableRva);
    for (unsigned tries = 0; tries < 1200 && !*table; ++tries)
        Sleep(50);
    if (!*table)
        return 0;

    auto registerCall = reinterpret_cast<RegisterInternalCall>(base + build->registerRva);
    registerCall("Ts3Conquistas.ShortcutInput::ConsumeShortcut", reinterpret_cast<void*>(&ConsumeShortcut));
    registerCall("Ts3Conquistas.ShortcutInput::BeginBadges", reinterpret_cast<void*>(&BeginBadges));
    registerCall("Ts3Conquistas.ShortcutInput::BadgeUnit", reinterpret_cast<void*>(&BadgeUnit));
    registerCall("Ts3Conquistas.ShortcutInput::EndBadge", reinterpret_cast<void*>(&EndBadge));
    registerCall("Ts3Conquistas.ShortcutInput::ShowBadges", reinterpret_cast<void*>(&ShowBadges));
    registerCall("Ts3Conquistas.ShortcutInput::HideBadges", reinterpret_cast<void*>(&HideBadges));
    OutputDebugStringW(L"Ts3Conquistas: input bridge registered.");

    const DWORD gameProcess = GetCurrentProcessId();
    bool held = false;
    for (;;) {
        Sleep(15);
        PumpBadges();
        DWORD owner = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &owner);
        const bool down = Down(VK_CONTROL) && Down(VK_SHIFT) && Down(BadgeKey) && !Down(VK_MENU);
        if (owner != gameProcess)
            InterlockedExchange(&pending, 0);
        else if (down && !held)
            InterlockedExchange(&pending, 1);
        held = down;
    }
}
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(instance);
        HANDLE thread = CreateThread(nullptr, 0, WatchShortcut, nullptr, 0, nullptr);
        if (thread)
            CloseHandle(thread);
    }
    return TRUE;
}

