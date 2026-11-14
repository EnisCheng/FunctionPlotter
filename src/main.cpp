#include "App.hpp"

#include <cstdio>
#include <exception>
#include <string>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace {

std::wstring toWide(const std::string& text) {
#ifdef _WIN32
    if (text.empty()) {
        return {};
    }
    const int length = MultiByteToWideChar(CP_UTF8, 0, text.c_str(),
                                           static_cast<int>(text.size()), nullptr, 0);
    if (length <= 0) {
        return L"Unknown error";
    }
    std::wstring result(static_cast<std::size_t>(length), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()),
                        result.data(), length);
    return result;
#else
    (void)text;
    return {};
#endif
}

int runApplication() {
#ifdef _WIN32
    SetProcessDPIAware();
#endif
    try {
        fp::App app;
        return app.run();
    } catch (const std::exception& error) {
        const std::string message = std::string("无法启动 Function Plotter：\n") + error.what();
#ifdef _WIN32
        MessageBoxW(nullptr, toWide(message).c_str(), L"函数绘图", MB_OK | MB_ICONERROR);
        OutputDebugStringW(toWide(message).c_str());
#else
        std::fprintf(stderr, "%s\n", message.c_str());
#endif
        return 1;
    }
}

} // namespace

int main() {
    return runApplication();
}

#ifdef _WIN32
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    return runApplication();
}
#endif
