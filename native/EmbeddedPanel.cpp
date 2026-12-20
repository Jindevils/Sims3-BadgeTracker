#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>
#include "EmbeddedPanel.h"

namespace {
struct EmbeddedAsset {
    int resource;
    const wchar_t* filename;
};
#include "PanelAssets.inc"

bool EnsureDirectory(const std::wstring& path) {
    if (CreateDirectoryW(path.c_str(), nullptr)) return true;
    const DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY);
}

bool WriteAsset(HMODULE module, const std::wstring& directory, const EmbeddedAsset& asset) {
    HRSRC resource = FindResourceW(module, MAKEINTRESOURCEW(asset.resource), MAKEINTRESOURCEW(10));
    if (!resource) return false;
    const DWORD size = SizeofResource(module, resource);
    HGLOBAL loaded = LoadResource(module, resource);
    const void* bytes = loaded ? LockResource(loaded) : nullptr;
    if (!bytes || !size) return false;

    const std::wstring path = directory + asset.filename;
    WIN32_FILE_ATTRIBUTE_DATA info{};
    if (GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &info) &&
        !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) &&
        !info.nFileSizeHigh && info.nFileSizeLow == size)
        return true;

    const auto temporary = path + L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
    HANDLE file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr,
                              CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    const bool ok = WriteFile(file, bytes, size, &written, nullptr) && written == size;
    CloseHandle(file);
    if (ok && MoveFileExW(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING))
        return true;
    DeleteFileW(temporary.c_str());
    return false;
}

// Apaga uma pasta inteira; devolve false se algo ficou (painel antigo ainda aberto).
bool RemoveTree(const std::wstring& path) {
    WIN32_FIND_DATAW info{};
    HANDLE search = FindFirstFileW((path + L"\\*").c_str(), &info);
    bool ok = true;
    if (search != INVALID_HANDLE_VALUE) {
        do {
            const std::wstring name = info.cFileName;
            if (name == L"." || name == L"..") continue;
            const std::wstring child = path + L"\\" + name;
            if (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ok = RemoveTree(child) && ok;
            else {
                SetFileAttributesW(child.c_str(), FILE_ATTRIBUTE_NORMAL);
                ok = DeleteFileW(child.c_str()) && ok;
            }
        } while (FindNextFileW(search, &info));
        FindClose(search);
    }
    return RemoveDirectoryW(path.c_str()) && ok;
}

// Modo de teste: um painel em <app>\PainelTeste\ substitui o embutido na próxima abertura, sem reiniciar
// o jogo. Vira uma cópia com a data no nome, ao lado dos arquivos do painel (o painel aberto segura o arquivo).
std::wstring TestPanel(const std::wstring& app, const std::wstring& directory, const wchar_t* exeName) {
    const std::wstring source = app + L"\\PainelTeste\\" + exeName;
    WIN32_FILE_ATTRIBUTE_DATA info{};
    if (!GetFileAttributesExW(source.c_str(), GetFileExInfoStandard, &info)) return {};
    const ULONGLONG stamp = (static_cast<ULONGLONG>(info.ftLastWriteTime.dwHighDateTime) << 32) | info.ftLastWriteTime.dwLowDateTime;
    const std::wstring target = directory + L"teste-" + std::to_wstring(stamp) + L".exe";
    if (GetFileAttributesW(target.c_str()) == INVALID_FILE_ATTRIBUTES && !CopyFileW(source.c_str(), target.c_str(), FALSE))
        return {};
    WIN32_FIND_DATAW found{};
    HANDLE search = FindFirstFileW((directory + L"teste-*.exe").c_str(), &found);
    if (search != INVALID_HANDLE_VALUE) {
        do {
            const std::wstring old = directory + found.cFileName;
            if (old != target) DeleteFileW(old.c_str());
        } while (FindNextFileW(search, &found));
        FindClose(search);
    }
    return target;
}

// Cada versão extrai o painel numa pasta própria: as das versões anteriores saem.
void RemoveOldCopies(const std::wstring& cache) {
    WIN32_FIND_DATAW info{};
    HANDLE search = FindFirstFileW((cache + L"\\*").c_str(), &info);
    if (search == INVALID_HANDLE_VALUE) return;
    do {
        const std::wstring name = info.cFileName;
        if (!(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || name == L"." || name == L".." || name == assetVersion)
            continue;
        RemoveTree(cache + L"\\" + name);
    } while (FindNextFileW(search, &info));
    FindClose(search);
}
}

std::wstring PrepareEmbeddedPanel() {
    HMODULE module = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&PrepareEmbeddedPanel), &module))
        return {};

    wchar_t local[MAX_PATH]{};
    const DWORD size = GetEnvironmentVariableW(L"LOCALAPPDATA", local, MAX_PATH);
    if (!size || size >= MAX_PATH) return {};
    const auto app = std::wstring(local, size) + L"\\Ts3Conquistas";
    const auto cache = app + L"\\Viewer";
    const auto version = cache + L"\\" + assetVersion;
    const auto directory = version + L"\\";
    if (!EnsureDirectory(app) || !EnsureDirectory(cache) || !EnsureDirectory(version) ||
        !EnsureDirectory(directory + L"Ts3Emblemas"))
        return {};
    for (const auto& asset : embeddedAssets)
        if (!WriteAsset(module, directory, asset)) return {};
    static bool cleaned = false;
    if (!cleaned) { cleaned = true; RemoveOldCopies(cache); }
    const auto test = TestPanel(app, directory, L"Ts3ConquistasPainel.exe");
    if (!test.empty()) return test;
    return directory + L"Ts3ConquistasPainel.exe";
}
