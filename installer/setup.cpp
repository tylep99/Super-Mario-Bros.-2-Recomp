#include <windows.h>
#include <shobjidl.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <bcrypt.h>
#include <string>
#include <vector>
#include <utility>

#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "shlwapi.lib")

namespace {
constexpr wchar_t kRomSha256[] = L"7AAAF89257B1653B70104C6AC1539EAFA87B714D38A2F118EB419BF6F67F1559";
constexpr wchar_t kRomFilename[] = L"Super Mario Bros. 2 (USA) (Rev 1).nes";

enum ResourceId : int {
    kNativeGameExe = 101,
    kSdl = 102,
    kConcrt = 103,
    kMsvcp = 104,
    kMsvcp1 = 105,
    kMsvcp2 = 106,
    kMsvcpAtomic = 107,
    kMsvcpCodecvt = 108,
    kVcruntime = 109,
    kVcruntime1 = 110,
    kConfig = 111,
    kReplayManifest = 112,
    kGameLauncher = 113,
    kUiAssetsFirst = 114,
};

std::wstring Join(const std::wstring& a, const std::wstring& b) {
    return a + L"\\" + b;
}

void Error(const wchar_t* message) {
    MessageBoxW(nullptr, message, L"Super Mario Bros. 2 Setup", MB_OK | MB_ICONERROR);
}

bool HashFile(const std::wstring& path, std::wstring& hex) {
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                              FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;

    BCRYPT_ALG_HANDLE algorithm = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    bool ok = false;
    DWORD objectBytes = 0, resultBytes = 0;
    std::vector<UCHAR> object, digest(32);
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) >= 0 &&
        BCryptGetProperty(algorithm, BCRYPT_OBJECT_LENGTH, reinterpret_cast<PUCHAR>(&objectBytes),
                          sizeof(objectBytes), &resultBytes, 0) >= 0) {
        object.resize(objectBytes);
        if (BCryptCreateHash(algorithm, &hash, object.data(), objectBytes, nullptr, 0, 0) >= 0) {
            UCHAR buffer[65536];
            ok = true;
            for (;;) {
                DWORD readBytes = 0;
                if (!ReadFile(file, buffer, sizeof(buffer), &readBytes, nullptr)) { ok = false; break; }
                if (readBytes == 0) break;
                if (BCryptHashData(hash, buffer, readBytes, 0) < 0) { ok = false; break; }
            }
            if (ok && BCryptFinishHash(hash, digest.data(), static_cast<ULONG>(digest.size()), 0) >= 0) {
                static constexpr wchar_t digits[] = L"0123456789ABCDEF";
                hex.clear();
                for (UCHAR byte : digest) {
                    hex.push_back(digits[byte >> 4]);
                    hex.push_back(digits[byte & 15]);
                }
            } else {
                ok = false;
            }
        }
    }
    if (hash) BCryptDestroyHash(hash);
    if (algorithm) BCryptCloseAlgorithmProvider(algorithm, 0);
    CloseHandle(file);
    return ok;
}

std::wstring PickRom() {
    IFileOpenDialog* dialog = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&dialog)))) return {};
    COMDLG_FILTERSPEC filters[] = {{L"NES ROM files (*.nes)", L"*.nes"}, {L"All files (*.*)", L"*.*"}};
    DWORD options = 0;
    dialog->GetOptions(&options);
    dialog->SetOptions(options | FOS_FORCEFILESYSTEM | FOS_FILEMUSTEXIST | FOS_PATHMUSTEXIST);
    dialog->SetFileTypes(2, filters);
    dialog->SetFileTypeIndex(1);
    dialog->SetDefaultExtension(L"nes");
    dialog->SetTitle(L"Select your Super Mario Bros. 2 (USA, Rev 1) ROM");
    std::wstring result;
    if (SUCCEEDED(dialog->Show(nullptr))) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dialog->GetResult(&item))) {
            PWSTR path = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
                result = path;
                CoTaskMemFree(path);
            }
            item->Release();
        }
    }
    dialog->Release();
    return result;
}

bool EnsureDirectory(const std::wstring& path) {
    int result = SHCreateDirectoryExW(nullptr, path.c_str(), nullptr);
    return result == ERROR_SUCCESS || result == ERROR_ALREADY_EXISTS || result == ERROR_FILE_EXISTS;
}

bool ExtractResource(HINSTANCE instance, int id, const std::wstring& destination, bool preserveExisting) {
    if (preserveExisting && GetFileAttributesW(destination.c_str()) != INVALID_FILE_ATTRIBUTES) return true;
    HRSRC resource = FindResourceW(instance, MAKEINTRESOURCEW(id), RT_RCDATA);
    if (!resource) return false;
    HGLOBAL loaded = LoadResource(instance, resource);
    const auto* bytes = static_cast<const BYTE*>(LockResource(loaded));
    DWORD remaining = SizeofResource(instance, resource);
    if (!bytes || remaining == 0) return false;

    HANDLE file = CreateFileW(destination.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    bool ok = true;
    while (remaining) {
        DWORD written = 0;
        DWORD count = remaining > 1024 * 1024 ? 1024 * 1024 : remaining;
        if (!WriteFile(file, bytes, count, &written, nullptr) || written != count) { ok = false; break; }
        bytes += written;
        remaining -= written;
    }
    if (!CloseHandle(file)) ok = false;
    if (!ok) DeleteFileW(destination.c_str());
    return ok;
}

bool MakeDesktopShortcut(const std::wstring& game, const std::wstring& installDir) {
    IShellLinkW* link = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&link)))) return false;
    link->SetPath(game.c_str());
    link->SetArguments(L"");
    link->SetWorkingDirectory(installDir.c_str());
    link->SetDescription(L"Play Super Mario Bros. 2 (USA, Rev 1)");

    IPersistFile* persist = nullptr;
    bool ok = false;
    if (SUCCEEDED(link->QueryInterface(IID_PPV_ARGS(&persist)))) {
        PWSTR desktop = nullptr;
        if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Desktop, KF_FLAG_CREATE, nullptr, &desktop))) {
            std::wstring shortcut = Join(desktop, L"Super Mario Bros. 2 Recomp.lnk");
            ok = SUCCEEDED(persist->Save(shortcut.c_str(), TRUE));
            CoTaskMemFree(desktop);
        }
        persist->Release();
    }
    link->Release();
    return ok;
}

bool Install(HINSTANCE instance, const std::wstring& romSource) {
    wchar_t modulePath[32768] = {};
    DWORD moduleLength = GetModuleFileNameW(instance, modulePath, _countof(modulePath));
    if (moduleLength == 0 || moduleLength >= _countof(modulePath)) {
        Error(L"Windows could not locate the setup program.");
        return false;
    }
    std::wstring projectDir(modulePath, moduleLength);
    size_t separator = projectDir.find_last_of(L"\\/");
    if (separator == std::wstring::npos) {
        Error(L"Could not find the project folder containing setup.exe.");
        return false;
    }
    projectDir.resize(separator);

    std::wstring installDir = Join(projectDir, L"game");
    if (!EnsureDirectory(installDir)) {
        Error(L"Could not create the game installation folder.");
        return false;
    }

    struct Payload { int id; const wchar_t* path; bool preserve; };
    const Payload files[] = {
        {kGameLauncher, L"SMB2USA.exe", false},
        {kNativeGameExe, L"SMB2USA-native.exe", false},
        {kSdl, L"SDL2.dll", false},
        {kConcrt, L"concrt140.dll", false},
        {kMsvcp, L"msvcp140.dll", false},
        {kMsvcp1, L"msvcp140_1.dll", false},
        {kMsvcp2, L"msvcp140_2.dll", false},
        {kMsvcpAtomic, L"msvcp140_atomic_wait.dll", false},
        {kMsvcpCodecvt, L"msvcp140_codecvt_ids.dll", false},
        {kVcruntime, L"vcruntime140.dll", false},
        {kVcruntime1, L"vcruntime140_1.dll", false},
        {kConfig, L"config.ini", true},
    };
    for (const auto& file : files) {
        if (!ExtractResource(instance, file.id, Join(installDir, file.path), file.preserve)) {
            Error(L"The installer could not write the game files. Check that you have enough disk space and that the game folder is not in use.");
            return false;
        }
    }

    const std::wstring manifestRelative = L"mods\\packages\\nesrecomp.developer.replay\\1.0.0\\manifest.toml";
    std::wstring manifestPath = Join(installDir, manifestRelative);
    if (!EnsureDirectory(Join(installDir, L"mods\\packages\\nesrecomp.developer.replay\\1.0.0")) ||
        !ExtractResource(instance, kReplayManifest, manifestPath, false)) {
        Error(L"The installer could not set up the game support files.");
        return false;
    }

    const wchar_t* assetPaths[] = {
        L"assets\\fonts\\LatoLatin-Bold.ttf", L"assets\\fonts\\LatoLatin-Regular.ttf",
        L"assets\\fonts\\NotoSansSymbols2-Regular.ttf", L"assets\\fonts\\OpenMoji-black-glyf.ttf",
        L"assets\\img\\brand_mark.tga", L"assets\\img\\brand_nes.tga", L"assets\\img\\flags.png",
        L"assets\\img\\pad_nes.tga", L"assets\\img\\verdict_bad.tga", L"assets\\img\\verdict_none.tga",
        L"assets\\img\\verdict_ok.tga", L"assets\\img\\verdict_warn.tga",
    };
    if (!EnsureDirectory(Join(installDir, L"assets\\fonts")) || !EnsureDirectory(Join(installDir, L"assets\\img"))) {
        Error(L"The installer could not create the game support folders.");
        return false;
    }
    for (size_t i = 0; i < _countof(assetPaths); ++i) {
        if (!ExtractResource(instance, kUiAssetsFirst + static_cast<int>(i), Join(installDir, assetPaths[i]), false)) {
            Error(L"The installer could not install the game menu assets.");
            return false;
        }
    }

    std::wstring installedRom = Join(installDir, kRomFilename);
    wchar_t fullSource[32768] = {}, fullTarget[32768] = {};
    GetFullPathNameW(romSource.c_str(), _countof(fullSource), fullSource, nullptr);
    GetFullPathNameW(installedRom.c_str(), _countof(fullTarget), fullTarget, nullptr);
    if (_wcsicmp(fullSource, fullTarget) != 0 && !CopyFileW(romSource.c_str(), installedRom.c_str(), FALSE)) {
        Error(L"The ROM was verified, but Windows could not copy it into the game folder.");
        return false;
    }

    std::wstring gameExe = Join(installDir, L"SMB2USA.exe");
    if (!MakeDesktopShortcut(gameExe, installDir)) {
        Error(L"The game was installed, but Windows could not create the desktop shortcut.");
        return false;
    }
    std::wstring message = L"Super Mario Bros. 2 has been installed.\n\nA shortcut is on your desktop.\n\nInstalled to:\n" + installDir;
    MessageBoxW(nullptr, message.c_str(), L"Setup complete", MB_OK | MB_ICONINFORMATION);
    return true;
}
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    HRESULT comResult = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (FAILED(comResult)) {
        Error(L"Windows could not start the file picker.");
        return 1;
    }

    int result = 0;
    int intro = MessageBoxW(nullptr,
        L"This setup installs Super Mario Bros. 2 (USA, Rev 1).\n\nSelect your own .nes ROM when prompted. The ROM is not included in this installer.",
        L"Super Mario Bros. 2 Setup", MB_OKCANCEL | MB_ICONINFORMATION);
    if (intro == IDOK) {
        std::wstring rom = PickRom();
        if (!rom.empty()) {
            std::wstring extension = PathFindExtensionW(rom.c_str());
            if (_wcsicmp(extension.c_str(), L".nes") != 0) {
                Error(L"Please select a file with the .nes extension.");
                result = 1;
            } else {
                std::wstring hash;
                if (!HashFile(rom, hash)) {
                    Error(L"Windows could not read the selected ROM.");
                    result = 1;
                } else if (_wcsicmp(hash.c_str(), kRomSha256) != 0) {
                    Error(L"That file is not the supported Super Mario Bros. 2 (USA, Rev 1) ROM. Select the matching .nes file and try again.");
                    result = 1;
                } else if (!Install(instance, rom)) {
                    result = 1;
                }
            }
        }
    }
    CoUninitialize();
    return result;
}
