
#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <string>
#include <vector>
#include <cwchar>

#pragma comment(lib, "shell32.lib")

static const wchar_t* kDefaultGameProcesses[] = {
    L"GTA5_Enhanced.exe",
    L"GTA5_Enhanced_BE.exe"
};

static bool FileExistsW(const std::wstring& path) {
    DWORD attrs = GetFileAttributesW(path.c_str());

    return attrs != INVALID_FILE_ATTRIBUTES &&
        !(attrs & FILE_ATTRIBUTE_DIRECTORY);
}

static bool DirectoryExistsW(const std::wstring& path) {
    DWORD attrs = GetFileAttributesW(path.c_str());

    return attrs != INVALID_FILE_ATTRIBUTES &&
        (attrs & FILE_ATTRIBUTE_DIRECTORY);
}

static std::wstring GetFileNameFromPath(const std::wstring& path) {
    size_t pos = path.find_last_of(L"\\/");

    if (pos == std::wstring::npos) {
        return path;
    }

    return path.substr(pos + 1);
}

static bool GetAbsolutePath(
    const std::wstring& path,
    std::wstring& result
) {
    DWORD size = GetFullPathNameW(
        path.c_str(),
        0,
        nullptr,
        nullptr
    );

    if (!size) {
        return false;
    }

    std::vector<wchar_t> buffer(size + 1);

    DWORD written = GetFullPathNameW(
        path.c_str(),
        static_cast<DWORD>(buffer.size()),
        buffer.data(),
        nullptr
    );

    if (!written || written >= buffer.size()) {
        return false;
    }

    result.assign(buffer.data(), written);

    return true;
}

static bool FindGTAVEnhancedOnDrives(
    std::wstring& outDirectory
) {
    DWORD drivesMask = GetLogicalDrives();

    if (!drivesMask) {
        return false;
    }

    for (int i = 0; i < 26; ++i) {
        if (!(drivesMask & (1u << i))) {
            continue;
        }

        wchar_t driveLetter = static_cast<wchar_t>(L'A' + i);

        std::wstring dir;

        if (driveLetter == L'C') {
            dir = L"C:\\Program Files\\Rockstar Games\\Grand Theft Auto V Enhanced";
        }
        else {
            dir = std::wstring(1, driveLetter) +
                L":\\Rockstar Games\\Grand Theft Auto V Enhanced";
        }

        if (FileExistsW(dir + L"\\PlayGTAV.exe")) {
            outDirectory = dir;
            return true;
        }
    }

    return false;
}

static bool IsAnyTargetRunning(
    const std::vector<std::wstring>& targets,
    bool& outRunning
) {
    outRunning = false;

    HANDLE snap = CreateToolhelp32Snapshot(
        TH32CS_SNAPPROCESS,
        0
    );

    if (snap == INVALID_HANDLE_VALUE) {
        return false;
    }

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);

    if (!Process32FirstW(snap, &pe)) {
        DWORD error = GetLastError();

        CloseHandle(snap);

        return error == ERROR_NO_MORE_FILES;
    }

    do {
        for (const auto& target : targets) {
            if (_wcsicmp(pe.szExeFile, target.c_str()) == 0) {
                outRunning = true;

                CloseHandle(snap);

                return true;
            }
        }
    } while (Process32NextW(snap, &pe));

    DWORD error = GetLastError();

    CloseHandle(snap);

    return error == ERROR_NO_MORE_FILES;
}

static void ClearSteamEnv() {
    SetEnvironmentVariableW(L"SteamAppId", nullptr);
    SetEnvironmentVariableW(L"SteamGameId", nullptr);
    SetEnvironmentVariableW(L"SteamOverlayGameId", nullptr);
    SetEnvironmentVariableW(L"SteamClientLaunch", nullptr);
    SetEnvironmentVariableW(L"SteamClientAppId", nullptr);
}

static bool LaunchTarget(
    const std::wstring& exePath,
    const std::wstring& workDir
) {
    SHELLEXECUTEINFOW sei{};

    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_FLAG_NO_UI | SEE_MASK_NOCLOSEPROCESS;
    sei.lpVerb = L"open";
    sei.lpFile = exePath.c_str();
    sei.lpDirectory = workDir.c_str();
    sei.nShow = SW_SHOWNORMAL;

    if (!ShellExecuteExW(&sei)) {
        return false;
    }

    if (sei.hProcess) {
        CloseHandle(sei.hProcess);
    }

    return true;
}

static void ShowError(const wchar_t* message) {
    MessageBoxW(
        nullptr,
        message,
        L"Launcher error",
        MB_OK | MB_ICONERROR | MB_SETFOREGROUND
    );
}

static void ParseArgs(
    bool& hasLaunchArg,
    std::wstring& outDirectory,
    bool& hasExeArg,
    std::wstring& outExe
) {
    hasLaunchArg = false;
    hasExeArg = false;

    int argc = 0;

    LPWSTR* argv = CommandLineToArgvW(
        GetCommandLineW(),
        &argc
    );

    if (!argv) {
        return;
    }

    for (int i = 1; i < argc; ++i) {
        if (_wcsicmp(argv[i], L"--launch") == 0 && i + 1 < argc) {
            outDirectory = argv[++i];
            hasLaunchArg = true;
        }
        else if (_wcsicmp(argv[i], L"--exe") == 0 && i + 1 < argc) {
            outExe = argv[++i];
            hasExeArg = true;
        }
    }

    LocalFree(argv);
}

int WINAPI wWinMain(
    _In_ HINSTANCE,
    _In_opt_ HINSTANCE,
    _In_ PWSTR,
    _In_ int
) {
    ClearSteamEnv();

    bool hasLaunchArg = false;
    bool hasExeArg = false;

    std::wstring gameDirectory;
    std::wstring gameExe;

    ParseArgs(
        hasLaunchArg,
        gameDirectory,
        hasExeArg,
        gameExe
    );

    std::vector<std::wstring> targets;

    if (hasLaunchArg || hasExeArg) {
        if (!hasLaunchArg || !hasExeArg) {
            ShowError(
                L"Both --launch and --exe arguments are required."
            );

            return 1;
        }

        if (gameExe.empty() ||
            gameExe == L"." ||
            gameExe == L".." ||
            gameExe.find_first_of(L"\\/") != std::wstring::npos) {

            ShowError(L"Invalid executable name.");
            return 1;
        }

        std::wstring absoluteDirectory;

        if (!GetAbsolutePath(gameDirectory, absoluteDirectory)) {
            ShowError(L"Invalid game directory.");
            return 1;
        }

        gameDirectory = absoluteDirectory;

        if (!DirectoryExistsW(gameDirectory)) {
            ShowError(
                L"Game not found, please try "
                L"'--launch \"X:\\path\\to\\game\" --exe game.exe' "
                L"in start options."
            );

            return 1;
        }

        targets.emplace_back(gameExe);
    }
    else {
        if (!FindGTAVEnhancedOnDrives(gameDirectory)) {
            ShowError(
                L"Game not found, please try "
                L"'--launch \"X:\\path\\to\\game\" --exe game.exe' "
                L"in start options."
            );

            return 1;
        }

        for (const wchar_t* process : kDefaultGameProcesses) {
            targets.emplace_back(process);
        }

        gameExe = L"PlayGTAV.exe";
    }

    std::wstring executablePath =
        gameDirectory + L"\\" + gameExe;

    if (!FileExistsW(executablePath)) {
        ShowError(
            L"Game executable not found, please check "
            L"your --launch and --exe arguments."
        );

        return 1;
    }

    bool running = false;

    if (!IsAnyTargetRunning(targets, running)) {
        ShowError(L"Failed to enumerate running processes.");
        return 1;
    }

    if (!running) {
        if (!LaunchTarget(executablePath, gameDirectory)) {
            ShowError(L"Failed to launch the game.");
            return 1;
        }
    }

    bool gameStarted = false;

    for (int i = 0; i < 180; ++i) {
        if (!IsAnyTargetRunning(targets, running)) {
            ShowError(L"Failed to enumerate running processes.");
            return 1;
        }

        if (running) {
            gameStarted = true;
            break;
        }

        Sleep(1000);
    }

    if (!gameStarted) {
        return 0;
    }

    while (true) {
        if (!IsAnyTargetRunning(targets, running)) {
            ShowError(L"Failed to enumerate running processes.");
            return 1;
        }

        if (!running) {
            break;
        }

        Sleep(1000);
    }

    return 0;
}
