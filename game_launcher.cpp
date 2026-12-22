#include <cstring>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>

#if defined(_WIN32)
#include <windows.h>
#include <shellapi.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#include <unistd.h>
#include <sys/wait.h>
#else
#include <unistd.h>
#include <sys/wait.h>
#endif

namespace fs = std::filesystem;

namespace {
constexpr char kRomName[] = "Super Mario Bros. 2 (USA) (Rev 1).nes";
#if defined(_WIN32)
constexpr char kEngineName[] = "SMB2USA-native.exe";
#else
constexpr char kEngineName[] = "SMB2USA-native";
#endif

std::string GetModuleDir() {
#if defined(_WIN32)
    wchar_t modulePath[MAX_PATH];
    DWORD len = GetModuleFileNameW(nullptr, modulePath, MAX_PATH);
    if (len == 0 || len == MAX_PATH) return {};
    std::wstring wpath(modulePath, len);
    size_t pos = wpath.find_last_of(L"\\/");
    if (pos == std::wstring::npos) return {};
    return std::string(wpath.begin(), wpath.begin() + pos);
#elif defined(__APPLE__)
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::string buf(size, '\0');
    if (_NSGetExecutablePath(buf.data(), &size) != 0) return {};
    return fs::path(buf.c_str()).parent_path().string();
#else
    char buf[4096];
    ssize_t len = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (len <= 0) return {};
    buf[len] = '\0';
    return fs::path(buf).parent_path().string();
#endif
}

bool FileExists(const std::string& path) {
#if defined(_WIN32)
    DWORD attrs = GetFileAttributesA(path.c_str());
    return attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY);
#else
    return fs::exists(path) && fs::is_regular_file(path);
#endif
}

std::string GetFullPath(const std::string& path) {
#if defined(_WIN32)
    char fullPath[MAX_PATH];
    DWORD len = GetFullPathNameA(path.c_str(), MAX_PATH, fullPath, nullptr);
    if (len == 0 || len >= MAX_PATH) return {};
    return std::string(fullPath, len);
#else
    return fs::absolute(path).string();
#endif
}

void ShowError(const std::string& message) {
#if defined(_WIN32)
    MessageBoxA(nullptr, message.c_str(), "Super Mario Bros. 2", MB_OK | MB_ICONERROR);
#else
    std::cerr << "Error: " << message << std::endl;
#endif
}

std::vector<std::string> GetArguments(int argc, char* argv[]) {
    std::vector<std::string> args;
    std::string gameDir = GetModuleDir();
    std::string enginePath = gameDir + "/" + kEngineName;

    if (!FileExists(enginePath)) {
        ShowError("The recompiled game files are missing. Run setup again to repair the game folder.");
        return {};
    }

    if (argc > 1) {
        // RecompLauncher supplies the player's ROM as the first argument.
        std::string rom = GetFullPath(argv[1]);
        if (!FileExists(rom)) {
            ShowError("The selected game ROM could not be found.");
            return {};
        }
        args.push_back(rom);
        for (int i = 2; i < argc; ++i) args.push_back(argv[i]);
    } else {
        // A release keeps the ROM beside the executable. A development build
        // leaves it in the project root, which is a few levels above the
        // build directory, so walk up until it turns up.
        std::string rom = gameDir + "/" + kRomName;
        fs::path dir = gameDir;
        for (int i = 0; !FileExists(rom) && i < 6 && dir.has_parent_path(); ++i) {
            dir = dir.parent_path();
            rom = (dir / kRomName).string();
        }
        if (!FileExists(rom)) {
            ShowError("The game ROM is missing. Run setup and select the supported .nes file.");
            return {};
        }
        args.push_back(GetFullPath(rom));
    }
    return args;
}

int LaunchGame(const std::vector<std::string>& args, const std::string& enginePath) {
    if (args.empty()) return 1;

#if defined(_WIN32)
    // Build command line for CreateProcess
    std::string cmdLine = "\"" + enginePath + "\"";
    for (const auto& arg : args) {
        cmdLine += " \"" + arg + "\"";
    }

    STARTUPINFOA si = { sizeof(si) };
    PROCESS_INFORMATION pi;
    if (!CreateProcessA(enginePath.c_str(), &cmdLine[0], nullptr, nullptr, FALSE,
                        0, nullptr, GetModuleDir().c_str(), &si, &pi)) {
        ShowError("Could not start the recompiled game.");
        return 1;
    }
    CloseHandle(pi.hThread);
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD exitCode = 1;
    GetExitCodeProcess(pi.hProcess, &exitCode);
    CloseHandle(pi.hProcess);
    return static_cast<int>(exitCode);
#else
    // Linux/macOS: use fork/exec
    pid_t pid = fork();
    if (pid < 0) {
        ShowError("Could not start the recompiled game.");
        return 1;
    }
    if (pid == 0) {
        // Child process
        std::vector<char*> argv;
        argv.push_back(const_cast<char*>(enginePath.c_str()));
        for (const auto& arg : args) {
            argv.push_back(const_cast<char*>(arg.c_str()));
        }
        argv.push_back(nullptr);
        execv(enginePath.c_str(), argv.data());
        // If execv returns, it failed
        std::cerr << "execv failed: " << strerror(errno) << std::endl;
        _exit(1);
    } else {
        // Parent process
        int status;
        waitpid(pid, &status, 0);
        if (WIFEXITED(status)) return WEXITSTATUS(status);
        return 1;
    }
#endif
}
} // namespace

// Forward declaration for cross-platform entry point
int main_impl(int argc, char* argv[]);

#if defined(_WIN32)
// Windows GUI app needs WinMain, but we'll convert to main-style args
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    int argc = 0;
    LPWSTR* wargv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!wargv) return 1;

    std::vector<std::string> argv;
    argv.reserve(argc);
    for (int i = 0; i < argc; ++i) {
        int len = WideCharToMultiByte(CP_UTF8, 0, wargv[i], -1, nullptr, 0, nullptr, nullptr);
        std::string s(len - 1, '\0');
        WideCharToMultiByte(CP_UTF8, 0, wargv[i], -1, &s[0], len, nullptr, nullptr);
        argv.push_back(s);
    }
    LocalFree(wargv);

    std::vector<char*> cargv;
    cargv.reserve(argv.size() + 1);
    for (auto& s : argv) cargv.push_back(s.data());
    cargv.push_back(nullptr);

    return main_impl(static_cast<int>(argv.size()), cargv.data());
}
#else
int main(int argc, char* argv[]) {
    return main_impl(argc, argv);
}
#endif

int main_impl(int argc, char* argv[]) {
    std::string gameDir = GetModuleDir();
    if (gameDir.empty()) {
        ShowError("Could not locate the game folder.");
        return 1;
    }

    std::string enginePath = gameDir + "/" + kEngineName;
    if (!FileExists(enginePath)) {
        ShowError("The recompiled game files are missing. Run setup again to repair the game folder.");
        return 1;
    }

    auto args = GetArguments(argc, argv);
    if (args.empty()) return 1;

    return LaunchGame(args, enginePath);
}