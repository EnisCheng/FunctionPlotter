#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objbase.h>
#include <shlobj.h>

#include <filesystem>
#include <string>

namespace fs = std::filesystem;

namespace {

std::wstring moduleDirectory() {
    wchar_t buffer[32768]{};
    const DWORD length = GetModuleFileNameW(nullptr, buffer, 32768);
    if (length == 0) {
        return {};
    }
    return fs::path(std::wstring(buffer, length)).parent_path().wstring();
}

std::wstring knownFolder(REFKNOWNFOLDERID folder) {
    PWSTR path = nullptr;
    if (FAILED(SHGetKnownFolderPath(folder, KF_FLAG_DEFAULT, nullptr, &path)) || !path) {
        if (path) {
            CoTaskMemFree(path);
        }
        return {};
    }
    std::wstring result(path);
    CoTaskMemFree(path);
    return result;
}

void removeShortcuts() {
    const std::wstring desktop = knownFolder(FOLDERID_Desktop);
    if (!desktop.empty()) {
        std::error_code error;
        fs::remove(fs::path(desktop) / L"Function Plotter.lnk", error);
    }

    const std::wstring programs = knownFolder(FOLDERID_Programs);
    if (!programs.empty()) {
        std::error_code error;
        fs::remove_all(fs::path(programs) / L"Function Plotter", error);
    }
}

void removeRegistryEntry() {
    RegDeleteTreeW(HKEY_CURRENT_USER,
                   L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\FunctionPlotter");
}

} // namespace

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    const std::wstring installDirectory = moduleDirectory();
    if (installDirectory.empty()) {
        MessageBoxW(nullptr, L"无法确定安装目录。", L"Function Plotter",
                    MB_OK | MB_ICONERROR);
        return 1;
    }

    const int choice = MessageBoxW(
        nullptr,
        L"确定要卸载 Function Plotter 吗？\n\n"
        L"Uninstall Function Plotter from this computer?",
        L"Function Plotter 卸载 / Uninstall",
        MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2);
    if (choice != IDYES) {
        return 0;
    }

    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    removeShortcuts();
    removeRegistryEntry();
    CoUninitialize();

    // Tell the user before spawning the delayed cleanup. Once this dialog is
    // dismissed the uninstaller exits, allowing cmd.exe to remove the folder.
    MessageBoxW(nullptr, L"Function Plotter 已卸载。\n\nFunction Plotter has been removed.",
                L"Function Plotter", MB_OK | MB_ICONINFORMATION);

    const std::wstring command =
        L"cmd.exe /c ping -n 3 127.0.0.1 >nul & rmdir /s /q \"" + installDirectory + L"\"";

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION process{};
    std::wstring mutableCommand = command;
    CreateProcessW(nullptr, mutableCommand.data(), nullptr, nullptr, FALSE,
                   CREATE_NO_WINDOW, nullptr, L"C:\\", &startup, &process);
    if (process.hProcess) {
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
    }
    return 0;
}
