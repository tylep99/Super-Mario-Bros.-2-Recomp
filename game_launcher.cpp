#include <windows.h>
#include <shellapi.h>
#include <string>
#include <vector>

namespace {
constexpr wchar_t kRomName[] = L"Super Mario Bros. 2 (USA) (Rev 1).nes";
constexpr wchar_t kEngineName[] = L"SMB2USA-native.exe";

std::wstring QuoteArgument(const std::wstring& argument) {
    std::wstring quoted = L"\"";
    size_t slashes = 0;
    for (wchar_t ch : argument) {
        if (ch == L'\\') {
            ++slashes;
        } else if (ch == L'\"') {
            quoted.append(slashes * 2 + 1, L'\\');
            quoted.push_back(ch);
            slashes = 0;
        } else {
            quoted.append(slashes, L'\\');
            slashes = 0;
            quoted.push_back(ch);
        }
    }
    quoted.append(slashes * 2, L'\\');
    quoted.push_back(L'\"');
    return quoted;
}

std::wstring FullPath(const std::wstring& path) {
    DWORD needed = GetFullPathNameW(path.c_str(), 0, nullptr, nullptr);
    if (!needed) return {};
    std::vector<wchar_t> buffer(needed);
    DWORD written = GetFullPathNameW(path.c_str(), needed, buffer.data(), nullptr);
    return written && written < needed ? std::wstring(buffer.data(), written) : std::wstring();
}

bool IsFile(const std::wstring& path) {
    DWORD attributes = GetFileAttributesW(path.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY);
}

void ShowError(const wchar_t* message) {
    MessageBoxW(nullptr, message, L"Super Mario Bros. 2", MB_OK | MB_ICONERROR);
}
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    wchar_t modulePath[32768] = {};
    DWORD moduleLength = GetModuleFileNameW(nullptr, modulePath, _countof(modulePath));
    if (!moduleLength || moduleLength >= _countof(modulePath)) {
        ShowError(L"Could not locate the game folder.");
        return 1;
    }
    std::wstring module(modulePath, moduleLength);
    size_t separator = module.find_last_of(L"\\/");
    if (separator == std::wstring::npos) {
        ShowError(L"Could not locate the game folder.");
        return 1;
    }
    std::wstring gameDir = module.substr(0, separator);
    std::wstring engine = gameDir + L"\\" + kEngineName;
    if (!IsFile(engine)) {
        ShowError(L"The recompiled game files are missing. Run setup.exe again to repair the game folder.");
        return 1;
    }

    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv) {
        ShowError(L"Could not read the game launch options.");
        return 1;
    }
    std::vector<std::wstring> arguments;
    if (argc > 1) {
        // RecompLauncher supplies the player's ROM as the first argument.
        // Preserve any additional launch options unchanged.
        std::wstring rom = FullPath(argv[1]);
        if (!IsFile(rom)) {
            LocalFree(argv);
            ShowError(L"The selected game ROM could not be found.");
            return 1;
        }
        arguments.push_back(rom);
        for (int i = 2; i < argc; ++i) arguments.emplace_back(argv[i]);
    } else {
        std::wstring rom = gameDir + L"\\" + kRomName;
        if (!IsFile(rom)) {
            // In the development build, the ROM remains in the project root.
            rom = FullPath(gameDir + L"\\..\\..\\" + kRomName);
        }
        if (!IsFile(rom)) {
            LocalFree(argv);
            ShowError(L"The game ROM is missing. Run setup.exe and select the supported .nes file.");
            return 1;
        }
        arguments.push_back(rom);
    }
    LocalFree(argv);

    std::wstring commandLine = QuoteArgument(engine);
    for (const auto& argument : arguments) {
        commandLine.push_back(L' ');
        commandLine += QuoteArgument(argument);
    }
    std::vector<wchar_t> mutableCommand(commandLine.begin(), commandLine.end());
    mutableCommand.push_back(L'\0');
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(engine.c_str(), mutableCommand.data(), nullptr, nullptr, FALSE,
                        0, nullptr, gameDir.c_str(), &startup, &process)) {
        ShowError(L"Windows could not start the recompiled game.");
        return 1;
    }
    CloseHandle(process.hThread);
    WaitForSingleObject(process.hProcess, INFINITE);
    DWORD exitCode = 1;
    GetExitCodeProcess(process.hProcess, &exitCode);
    CloseHandle(process.hProcess);
    return static_cast<int>(exitCode);
}
