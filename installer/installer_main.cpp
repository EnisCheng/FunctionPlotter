#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commctrl.h>
#include <objbase.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>

#include <cwctype>
#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

#ifndef FP_VERSION_STRING
#define FP_VERSION_STRING L"1.0.0"
#endif

constexpr int IDR_PAYLOAD = 101;

constexpr int IDC_PATH = 1001;
constexpr int IDC_BROWSE = 1002;
constexpr int IDC_DESKTOP_SHORTCUT = 1003;
constexpr int IDC_LAUNCH_APP = 1004;
constexpr int IDC_INSTALL = 1005;
constexpr int IDC_CANCEL = 1006;
constexpr int IDC_STATUS = 1007;
constexpr int IDC_PROGRESS = 1008;

HINSTANCE g_instance{};
HWND g_window{};
HWND g_pathEdit{};
HWND g_browseButton{};
HWND g_desktopShortcut{};
HWND g_launchApp{};
HWND g_installButton{};
HWND g_cancelButton{};
HWND g_status{};
HWND g_progress{};
HFONT g_titleFont{};
HFONT g_bodyFont{};
HFONT g_smallFont{};
HBRUSH g_whiteBrush{};
bool g_installing{};

std::wstring readWindowText(HWND window) {
    const int length = GetWindowTextLengthW(window);
    if (length <= 0) {
        return {};
    }
    std::wstring value(static_cast<std::size_t>(length) + 1, L'\0');
    GetWindowTextW(window, value.data(), length + 1);
    value.resize(static_cast<std::size_t>(length));
    return value;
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

std::wstring defaultInstallPath() {
    const std::wstring local = knownFolder(FOLDERID_LocalAppData);
    if (local.empty()) {
        return L"C:\\Program Files\\FunctionPlotter";
    }
    return (fs::path(local) / L"Programs" / L"FunctionPlotter").wstring();
}

std::wstring systemTarPath() {
    wchar_t directory[MAX_PATH]{};
    GetSystemDirectoryW(directory, MAX_PATH);
    return (fs::path(directory) / L"tar.exe").wstring();
}

bool extractPayload(const fs::path& target, std::wstring& error) {
    HRSRC resource = FindResourceW(g_instance, MAKEINTRESOURCEW(IDR_PAYLOAD), RT_RCDATA);
    if (!resource) {
        error = L"安装包中缺少应用数据。\nThe application payload is missing.";
        return false;
    }
    const DWORD payloadSize = SizeofResource(g_instance, resource);
    HGLOBAL loaded = LoadResource(g_instance, resource);
    const void* payload = loaded ? LockResource(loaded) : nullptr;
    if (!payload || payloadSize == 0) {
        error = L"无法读取安装包数据。\nUnable to read the application payload.";
        return false;
    }

    const int directoryResult =
        SHCreateDirectoryExW(nullptr, target.c_str(), nullptr);
    if (directoryResult != ERROR_SUCCESS &&
        directoryResult != ERROR_ALREADY_EXISTS) {
        if (directoryResult == ERROR_ACCESS_DENIED) {
            error = L"没有权限创建安装目录。\n\n"
                    L"请关闭安装程序，右键 FunctionPlotter-Setup-*.exe，"
                    L"选择“以管理员身份运行”后重试。\n\n"
                    L"Access denied. Please close setup, right-click the "
                    L"installer, and choose 'Run as administrator'.";
        } else {
            error = L"无法创建安装目录。\nUnable to create the install folder.\n\n" +
                    target.wstring() + L"\nError" + std::to_wstring(directoryResult);
        }
        return false;
    }

    // Keep the temporary ZIP inside the target folder. This avoids relying on
    // a writable per-user TEMP path while the installer is running.
    const fs::path zipPath = target / L".functionplotter-payload.zip";
    DeleteFileW(zipPath.c_str());

    HANDLE file = CreateFileW(zipPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_TEMPORARY, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        const DWORD err = GetLastError();
        if (err == ERROR_ACCESS_DENIED) {
            error = L"没有权限写入安装目录。\n\n"
                    L"请以管理员身份重新运行本安装程序。\n\n"
                    L"Access denied writing to the install folder. "
                    L"Please re-run setup as administrator.";
        } else {
            error = L"无法写入临时文件。\nUnable to write a temporary file.";
        }
        return false;
    }
    DWORD written = 0;
    const BOOL writeOk = WriteFile(file, payload, payloadSize, &written, nullptr);
    CloseHandle(file);
    if (!writeOk || written != payloadSize) {
        DeleteFileW(zipPath.c_str());
        error = L"无法写入安装数据。\nUnable to write the installer payload.";
        return false;
    }

    const std::wstring tar = systemTarPath();
    if (!fs::exists(tar)) {
        DeleteFileW(zipPath.c_str());
        error = L"当前系统缺少 tar.exe（需要 Windows 10 1803 或更高版本）。\n"
                L"tar.exe is missing. Windows 10 1803 or newer is required.";
        return false;
    }

    std::wstring command = L"\"" + tar + L"\" -xf \"" + zipPath.wstring() +
                           L"\" -C \"" + target.wstring() + L"\"";
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION process{};
    std::vector<wchar_t> commandBuffer(command.begin(), command.end());
    commandBuffer.push_back(L'\0');

    const BOOL started = CreateProcessW(tar.c_str(), commandBuffer.data(), nullptr,
                                        nullptr, FALSE, CREATE_NO_WINDOW, nullptr,
                                        nullptr, &startup, &process);
    if (!started) {
        DeleteFileW(zipPath.c_str());
        error = L"无法启动解压程序。\nUnable to start the extraction tool.";
        return false;
    }

    WaitForSingleObject(process.hProcess, INFINITE);
    DWORD exitCode = 1;
    GetExitCodeProcess(process.hProcess, &exitCode);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    DeleteFileW(zipPath.c_str());

    if (exitCode != 0) {
        error = L"解压安装文件失败。\nFailed to extract the application files.";
        return false;
    }
    if (!fs::exists(target / L"FunctionPlotter.exe")) {
        error = L"安装文件不完整。\nThe extracted application is incomplete.";
        return false;
    }
    return true;
}

bool createShortcut(const fs::path& linkPath,
                    const std::wstring& target,
                    const std::wstring& workingDirectory,
                    const std::wstring& description) {
    std::error_code ec;
    fs::create_directories(linkPath.parent_path(), ec);

    IShellLinkW* link = nullptr;
    HRESULT result = CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER,
                                      IID_IShellLinkW, reinterpret_cast<void**>(&link));
    if (FAILED(result) || !link) {
        return false;
    }

    link->SetPath(target.c_str());
    link->SetWorkingDirectory(workingDirectory.c_str());
    link->SetDescription(description.c_str());
    link->SetIconLocation(target.c_str(), 0);

    IPersistFile* file = nullptr;
    result = link->QueryInterface(IID_IPersistFile, reinterpret_cast<void**>(&file));
    bool success = false;
    if (SUCCEEDED(result) && file) {
        result = file->Save(linkPath.c_str(), TRUE);
        success = SUCCEEDED(result);
        file->Release();
    }
    link->Release();
    return success;
}

void writeRegistry(const fs::path& target) {
    HKEY key = nullptr;
    const LSTATUS created = RegCreateKeyExW(
        HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\FunctionPlotter", 0,
        nullptr, 0, KEY_WRITE, nullptr, &key, nullptr);
    if (created != ERROR_SUCCESS) {
        return;
    }

    const std::wstring appPath = (target / L"FunctionPlotter.exe").wstring();
    const std::wstring uninstallPath = (target / L"Uninstall.exe").wstring();
    const std::wstring installPath = target.wstring();
    const std::wstring version = FP_VERSION_STRING;
    const std::wstring quotedUninstall = L"\"" + uninstallPath + L"\"";
    const std::wstring displayName = L"Function Plotter";
    const std::wstring publisher = L"Function Plotter";

    auto setString = [&](const wchar_t* name, const std::wstring& value) {
        RegSetValueExW(key, name, 0, REG_SZ,
                       reinterpret_cast<const BYTE*>(value.c_str()),
                       static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t)));
    };

    setString(L"DisplayName", displayName);
    setString(L"DisplayVersion", version);
    setString(L"Publisher", publisher);
    setString(L"InstallLocation", installPath);
    setString(L"DisplayIcon", appPath);
    setString(L"UninstallString", quotedUninstall);
    setString(L"QuietUninstallString", quotedUninstall);

    const DWORD one = 1;
    RegSetValueExW(key, L"NoModify", 0, REG_DWORD,
                   reinterpret_cast<const BYTE*>(&one), sizeof(one));
    RegSetValueExW(key, L"NoRepair", 0, REG_DWORD,
                   reinterpret_cast<const BYTE*>(&one), sizeof(one));
    RegCloseKey(key);
}

bool installApplication(const fs::path& target,
                        bool desktopShortcut,
                        bool launchApplication,
                        std::wstring& error) {
    if (target.empty()) {
        error = L"请选择一个安装目录。\nChoose an install folder.";
        return false;
    }

    std::error_code ec;
    if (fs::exists(target, ec) && !fs::is_empty(target, ec) &&
        !fs::exists(target / L"FunctionPlotter.exe", ec)) {
        const int choice = MessageBoxW(
            g_window,
            L"所选文件夹不为空，且看起来不是 Function Plotter 的安装目录。\n"
            L"仍要在这里安装吗？\n\n"
            L"The selected folder is not empty. Install here anyway?",
            L"Function Plotter Setup", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2);
        if (choice != IDYES) {
            return false;
        }
    }

    if (!extractPayload(target, error)) {
        return false;
    }

    const std::wstring appPath = (target / L"FunctionPlotter.exe").wstring();
    const std::wstring uninstallPath = (target / L"Uninstall.exe").wstring();
    const std::wstring workingDirectory = target.wstring();

    if (desktopShortcut) {
        const std::wstring desktop = knownFolder(FOLDERID_Desktop);
        if (!desktop.empty()) {
            createShortcut(fs::path(desktop) / L"Function Plotter.lnk", appPath,
                           workingDirectory, L"Function Plotter");
        }
    }

    const std::wstring programs = knownFolder(FOLDERID_Programs);
    if (!programs.empty()) {
        const fs::path menuFolder = fs::path(programs) / L"Function Plotter";
        createShortcut(menuFolder / L"Function Plotter.lnk", appPath, workingDirectory,
                       L"Function Plotter");
        createShortcut(menuFolder / L"Uninstall Function Plotter.lnk", uninstallPath,
                       workingDirectory, L"Uninstall Function Plotter");
    }

    writeRegistry(target);

    if (launchApplication) {
        ShellExecuteW(nullptr, L"open", appPath.c_str(), nullptr,
                      workingDirectory.c_str(), SW_SHOWNORMAL);
    }
    return true;
}

void setInstallingUi(bool installing) {
    g_installing = installing;
    EnableWindow(g_pathEdit, !installing);
    EnableWindow(g_browseButton, !installing);
    EnableWindow(g_desktopShortcut, !installing);
    EnableWindow(g_launchApp, !installing);
    EnableWindow(g_installButton, !installing);
    EnableWindow(g_cancelButton, !installing);
    ShowWindow(g_progress, installing ? SW_SHOW : SW_HIDE);
    SendMessageW(g_progress, PBM_SETMARQUEE, installing ? TRUE : FALSE, 30);
    SetWindowTextW(g_status, installing ? L"正在安装... / Installing..." : L"");
    UpdateWindow(g_status);
}

void beginInstall() {
    if (g_installing) {
        return;
    }

    std::wstring targetText = readWindowText(g_pathEdit);
    while (!targetText.empty() && iswspace(targetText.back())) {
        targetText.pop_back();
    }
    while (!targetText.empty() && iswspace(targetText.front())) {
        targetText.erase(targetText.begin());
    }
    if (targetText.empty()) {
        MessageBoxW(g_window, L"请选择一个安装目录。\nChoose an install folder.",
                    L"Function Plotter Setup", MB_OK | MB_ICONWARNING);
        return;
    }

    const bool desktopShortcut =
        SendMessageW(g_desktopShortcut, BM_GETCHECK, 0, 0) == BST_CHECKED;
    const bool launchApplication =
        SendMessageW(g_launchApp, BM_GETCHECK, 0, 0) == BST_CHECKED;

    setInstallingUi(true);
    std::wstring error;
    const bool success =
        installApplication(fs::path(targetText), desktopShortcut, launchApplication, error);
    setInstallingUi(false);

    if (!success) {
        if (!error.empty()) {
            MessageBoxW(g_window, error.c_str(), L"Function Plotter Setup",
                        MB_OK | MB_ICONERROR);
        }
        return;
    }

    MessageBoxW(g_window,
                L"Function Plotter 安装完成。\n\n"
                L"Function Plotter has been installed successfully.",
                L"Function Plotter Setup", MB_OK | MB_ICONINFORMATION);
    DestroyWindow(g_window);
}

void browseForFolder() {
    BROWSEINFOW browse{};
    browse.hwndOwner = g_window;
    browse.lpszTitle = L"选择 Function Plotter 安装目录 / Select install folder";
    browse.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    PIDLIST_ABSOLUTE item = SHBrowseForFolderW(&browse);
    if (!item) {
        return;
    }
    wchar_t path[MAX_PATH]{};
    if (SHGetPathFromIDListW(item, path)) {
        SetWindowTextW(g_pathEdit, path);
    }
    CoTaskMemFree(item);
}

void createControls(HWND window) {
    const std::wstring defaultPath = defaultInstallPath();

    auto createStatic = [&](const wchar_t* text, int x, int y, int width, int height,
                            HFONT font, int id = 0) {
        HWND control = CreateWindowExW(
            0, L"STATIC", text, WS_CHILD | WS_VISIBLE | SS_LEFT, x, y, width, height,
            window, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g_instance, nullptr);
        SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
        return control;
    };

    createStatic(L"Function Plotter", 28, 22, 520, 38, g_titleFont);
    createStatic(L"Version " FP_VERSION_STRING L"  ·  Windows x64", 30, 62, 520, 22,
                 g_smallFont);
    createStatic(L"默认安装到当前用户目录。\n"
                 L"如提示权限不足，请关闭本程序后右键选择\"以管理员身份运行\"再试。\n"
                 L"Installs per-user by default. If you see a permission error,"
                 L"close setup and re-run it as administrator.",
                 30, 94, 540, 86, g_bodyFont);
    createStatic(L"安装位置 / Install location", 30, 190, 400, 20, g_smallFont);

    g_pathEdit = CreateWindowExW(
        WS_EX_CLIENTEDGE, L"EDIT", defaultPath.c_str(),
        WS_CHILD | WS_VISIBLE | ES_LEFT | ES_AUTOHSCROLL, 30, 218, 420, 30, window,
        reinterpret_cast<HMENU>(IDC_PATH), g_instance, nullptr);
    SendMessageW(g_pathEdit, WM_SETFONT, reinterpret_cast<WPARAM>(g_bodyFont), TRUE);

    g_browseButton = CreateWindowExW(
        0, L"BUTTON", L"浏览 / Browse", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        456, 218, 114, 30, window, reinterpret_cast<HMENU>(IDC_BROWSE), g_instance,
        nullptr);
    SendMessageW(g_browseButton, WM_SETFONT, reinterpret_cast<WPARAM>(g_smallFont), TRUE);

    g_desktopShortcut = CreateWindowExW(
        0, L"BUTTON", L"桌面快捷方式 / Desktop shortcut",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 30, 266, 300, 24, window,
        reinterpret_cast<HMENU>(IDC_DESKTOP_SHORTCUT), g_instance, nullptr);
    SendMessageW(g_desktopShortcut, WM_SETFONT, reinterpret_cast<WPARAM>(g_smallFont), TRUE);
    SendMessageW(g_desktopShortcut, BM_SETCHECK, BST_CHECKED, 0);

    g_launchApp = CreateWindowExW(
        0, L"BUTTON", L"安装后启动 / Launch",
        WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 330, 266, 240, 24, window,
        reinterpret_cast<HMENU>(IDC_LAUNCH_APP), g_instance, nullptr);
    SendMessageW(g_launchApp, WM_SETFONT, reinterpret_cast<WPARAM>(g_smallFont), TRUE);
    SendMessageW(g_launchApp, BM_SETCHECK, BST_CHECKED, 0);

    g_status = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_LEFT,
                               30, 252, 540, 20, window,
                               reinterpret_cast<HMENU>(IDC_STATUS), g_instance, nullptr);
    SendMessageW(g_status, WM_SETFONT, reinterpret_cast<WPARAM>(g_smallFont), TRUE);

    g_progress = CreateWindowExW(
        0, PROGRESS_CLASSW, nullptr, WS_CHILD | PBS_MARQUEE, 30, 306, 540, 14, window,
        reinterpret_cast<HMENU>(IDC_PROGRESS), g_instance, nullptr);
    SendMessageW(g_progress, PBM_SETMARQUEE, TRUE, 30);
    ShowWindow(g_progress, SW_HIDE);

    g_installButton = CreateWindowExW(
        0, L"BUTTON", L"安装 / Install",
        WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 330, 350, 112, 36, window,
        reinterpret_cast<HMENU>(IDC_INSTALL), g_instance, nullptr);
    SendMessageW(g_installButton, WM_SETFONT, reinterpret_cast<WPARAM>(g_smallFont), TRUE);

    g_cancelButton = CreateWindowExW(
        0, L"BUTTON", L"取消 / Cancel", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 458,
        350, 112, 36, window, reinterpret_cast<HMENU>(IDC_CANCEL), g_instance, nullptr);
    SendMessageW(g_cancelButton, WM_SETFONT, reinterpret_cast<WPARAM>(g_smallFont), TRUE);
}

LRESULT CALLBACK windowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE:
        createControls(window);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT paint{};
        HDC dc = BeginPaint(window, &paint);
        RECT client{};
        GetClientRect(window, &client);
        FillRect(dc, &client, g_whiteBrush);
        RECT accent{0, 0, client.right, 6};
        HBRUSH accentBrush = CreateSolidBrush(RGB(47, 107, 255));
        FillRect(dc, &accent, accentBrush);
        DeleteObject(accentBrush);
        HPEN divider = CreatePen(PS_SOLID, 1, RGB(226, 235, 246));
        HGDIOBJ oldPen = SelectObject(dc, divider);
        MoveToEx(dc, 30, 186, nullptr);
        LineTo(dc, client.right - 30, 132);
        MoveToEx(dc, 30, 364, nullptr);
        LineTo(dc, client.right - 30, 300);
        SelectObject(dc, oldPen);
        DeleteObject(divider);
        EndPaint(window, &paint);
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetBkMode(dc, TRANSPARENT);
        HWND control = reinterpret_cast<HWND>(lParam);
        if (control == g_status) {
            SetTextColor(dc, RGB(96, 120, 148));
        } else {
            SetTextColor(dc, RGB(17, 38, 64));
        }
        return reinterpret_cast<LRESULT>(g_whiteBrush);
    }
    case WM_CTLCOLORBTN: {
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetBkColor(dc, RGB(255, 255, 255));
        return reinterpret_cast<LRESULT>(g_whiteBrush);
    }
    case WM_CTLCOLOREDIT: {
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetBkColor(dc, RGB(255, 255, 255));
        SetTextColor(dc, RGB(17, 38, 64));
        return reinterpret_cast<LRESULT>(g_whiteBrush);
    }
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_BROWSE:
            browseForFolder();
            return 0;
        case IDC_INSTALL:
            beginInstall();
            return 0;
        case IDC_CANCEL:
            if (!g_installing) {
                DestroyWindow(window);
            }
            return 0;
        default:
            break;
        }
        break;
    case WM_CLOSE:
        if (g_installing) {
            return 0;
        }
        DestroyWindow(window);
        return 0;
    case WM_DESTROY:
        if (g_titleFont) DeleteObject(g_titleFont);
        if (g_bodyFont) DeleteObject(g_bodyFont);
        if (g_smallFont) DeleteObject(g_smallFont);
        if (g_whiteBrush) DeleteObject(g_whiteBrush);
        PostQuitMessage(0);
        return 0;
    default:
        break;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    g_instance = instance;
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    INITCOMMONCONTROLSEX controls{};
    controls.dwSize = sizeof(controls);
    controls.dwICC = ICC_STANDARD_CLASSES | ICC_PROGRESS_CLASS;
    InitCommonControlsEx(&controls);

    g_titleFont = CreateFontW(-30, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                              CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    g_bodyFont = CreateFontW(-16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    g_smallFont = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                              CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    g_whiteBrush = CreateSolidBrush(RGB(255, 255, 255));

    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = windowProcedure;
    windowClass.hInstance = instance;
    windowClass.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hbrBackground = g_whiteBrush;
    windowClass.lpszClassName = L"FunctionPlotterSetupWindow";
    windowClass.hIconSm = windowClass.hIcon;
    RegisterClassExW(&windowClass);

    RECT desired{0, 0, 600, 406};
    AdjustWindowRectEx(&desired, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
                       FALSE, 0);
    const int width = desired.right - desired.left;
    const int height = desired.bottom - desired.top;
    RECT workArea{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &workArea, 0);
    const int x = workArea.left + ((workArea.right - workArea.left) - width) / 2;
    const int y = workArea.top + ((workArea.bottom - workArea.top) - height) / 2;

    g_window = CreateWindowExW(
        0, windowClass.lpszClassName, L"Function Plotter Setup",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU, x, y, width, height, nullptr, nullptr,
        instance, nullptr);
    if (!g_window) {
        CoUninitialize();
        return 1;
    }

    ShowWindow(g_window, SW_SHOW);
    UpdateWindow(g_window);

    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    CoUninitialize();
    return 0;
}
