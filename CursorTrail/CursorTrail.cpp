#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "Config.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <shellapi.h>

#include "CursorRestore.h"
#include "OsuOverlay.h"

#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "shell32.lib")
#endif

#ifdef _WIN32
namespace
{
OsuOverlay* g_overlay = nullptr;
HHOOK g_mouseHook = nullptr;

// SetSystemCursor replaces the real system cursors globally. The tray app (or
// this engine when run standalone) starts a watchdog that restores the user's
// cursor scheme even if the app is force-killed from Task Manager.
class SystemCursorHider
{
public:
    SystemCursorHider(bool enabled, bool startGuard)
        : m_enabled(false), m_startGuard(startGuard), m_guardStarted(false)
    {
        SetEnabled(enabled);
    }

    ~SystemCursorHider()
    {
        SetEnabled(false);
    }

    void SetEnabled(bool enabled)
    {
        if (enabled == m_enabled)
            return;

        if (enabled)
        {
            if (m_startGuard && !m_guardStarted)
            {
                const std::wstring guardPath = GuardPath();
                m_guardStarted = !guardPath.empty() &&
                                 StartCursorGuard(guardPath, GetCurrentProcessId());
            }

            HCURSOR blankTemplate = MakeBlankCursor();
            if (!blankTemplate)
                return;

            static const UINT cursorIds[] = {
                32512, 32513, 32514, 32515, 32516,
                32642, 32643, 32644, 32645, 32646, 32648, 32649, 32650, 32651,
            };
            for (const UINT id : cursorIds)
            {
                HCURSOR blank = CopyCursor(blankTemplate);
                if (!blank)
                    continue;

                // SetSystemCursor takes ownership only when it succeeds.
                if (!SetSystemCursor(blank, id))
                    DestroyCursor(blank);
            }
            DestroyCursor(blankTemplate);
            m_enabled = true;
            return;
        }

        // Reload the exact Windows scheme. Restoring duplicated HCURSOR values
        // from this process left user32's cache holding a different image than
        // the saved scheme, which showed up as a fake default arrow.
        CursorRestore::RestoreSystemCursors();
        m_enabled = false;
    }

private:
    static std::wstring GuardPath()
    {
        wchar_t executable[MAX_PATH] = {};
        const DWORD length = GetModuleFileNameW(nullptr, executable, MAX_PATH);
        if (length == 0 || length >= MAX_PATH)
            return std::wstring();

        const std::wstring full(executable, length);
        const size_t slash = full.find_last_of(L"\\/");
        if (slash == std::wstring::npos)
            return std::wstring();
        return full.substr(0, slash + 1) + L"CursorTrail.Guard.exe";
    }

    static bool StartCursorGuard(const std::wstring& path, DWORD parentPid)
    {
        if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES)
            return false;

        std::wstring command = L"\"" + path + L"\" --parent-pid " + std::to_wstring(parentPid);
        std::vector<wchar_t> buffer(command.begin(), command.end());
        buffer.push_back(L'\0');

        STARTUPINFOW startup = {};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION process = {};

        if (!CreateProcessW(path.c_str(), buffer.data(), nullptr, nullptr, FALSE,
                            CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process))
            return false;

        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        return true;
    }

    static HCURSOR MakeBlankCursor()
    {
        // For a monochrome cursor the AND mask bit must be 1 (transparent).
        // Using 0 here produced a 1x1 opaque black pixel at the hot spot.
        BYTE andBits[2] = { 0xFF, 0 };
        BYTE colorBits[2] = { 0, 0 };
        HBITMAP mask = CreateBitmap(1, 1, 1, 1, andBits);
        HBITMAP color = CreateBitmap(1, 1, 1, 1, colorBits);
        if (!mask || !color)
        {
            if (mask) DeleteObject(mask);
            if (color) DeleteObject(color);
            return nullptr;
        }

        ICONINFO info = {};
        info.fIcon = FALSE;
        info.hbmMask = mask;
        info.hbmColor = color;

        HCURSOR cursor = CreateIconIndirect(&info);
        DeleteObject(mask);
        DeleteObject(color);
        return cursor;
    }

    bool m_enabled;
    bool m_startGuard;
    bool m_guardStarted;
};

LRESULT CALLBACK LowLevelMouseProc(int code, WPARAM wParam, LPARAM lParam)
{
    if (code >= 0 && g_overlay)
    {
        const MSLLHOOKSTRUCT* info = reinterpret_cast<const MSLLHOOKSTRUCT*>(lParam);
        switch (wParam)
        {
        case WM_MOUSEMOVE:
            g_overlay->AddMousePoint(info->pt.x, info->pt.y);
            break;
        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
        case WM_MBUTTONDOWN:
        case WM_XBUTTONDOWN:
            g_overlay->SetPressed(true);
            break;
        case WM_LBUTTONUP:
        case WM_RBUTTONUP:
        case WM_MBUTTONUP:
        case WM_XBUTTONUP:
            g_overlay->SetPressed(false);
            break;
        default:
            break;
        }
        SetCursor(nullptr);
    }
    return CallNextHookEx(g_mouseHook, code, wParam, lParam);
}

std::vector<std::string> CommandLineArguments(int& argc)
{
    int wideCount = 0;
    LPWSTR* wideArgs = CommandLineToArgvW(GetCommandLineW(), &wideCount);
    std::vector<std::string> args;
    if (!wideArgs)
    {
        argc = 0;
        return args;
    }

    args.reserve(static_cast<size_t>(wideCount));
    for (int i = 0; i < wideCount; ++i)
    {
        const int bytes = WideCharToMultiByte(CP_UTF8, 0, wideArgs[i], -1, nullptr, 0,
                                              nullptr, nullptr);
        std::string value(bytes > 1 ? static_cast<size_t>(bytes - 1) : 0, '\0');
        if (bytes > 1)
            WideCharToMultiByte(CP_UTF8, 0, wideArgs[i], -1, &value[0], bytes, nullptr, nullptr);
        args.push_back(std::move(value));
    }
    LocalFree(wideArgs);
    argc = wideCount;
    return args;
}

void EnableDpiAwareness()
{
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (!user32)
        return;

    using SetContextFn = BOOL(WINAPI*)(PVOID);
    auto setContext = reinterpret_cast<SetContextFn>(
        GetProcAddress(user32, "SetProcessDpiAwarenessContext"));
    if (setContext)
    {
        // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2
        setContext(reinterpret_cast<PVOID>(static_cast<INT_PTR>(-4)));
        return;
    }

    using SetAwareFn = BOOL(WINAPI*)();
    auto setAware = reinterpret_cast<SetAwareFn>(GetProcAddress(user32, "SetProcessDpiAware"));
    if (setAware)
        setAware();
}

ULONGLONG ConfigTimestamp(const char* path)
{
    WIN32_FILE_ATTRIBUTE_DATA data = {};
    if (!GetFileAttributesExA(path, GetFileExInfoStandard, &data))
        return 0;
    return (static_cast<ULONGLONG>(data.ftLastWriteTime.dwHighDateTime) << 32) |
           data.ftLastWriteTime.dwLowDateTime;
}

std::chrono::nanoseconds FrameDurationFor(int fpsCap)
{
    if (fpsCap < 0)
        return std::chrono::nanoseconds(0); // unlimited

    int cap = fpsCap;
    if (cap == 0)
    {
        const GLFWvidmode* mode = glfwGetVideoMode(glfwGetPrimaryMonitor());
        cap = mode && mode->refreshRate > 0 ? mode->refreshRate : 60;
    }
    cap = (std::max)(1, (std::min)(cap, 1000));
    return std::chrono::nanoseconds(1000000000LL / cap);
}

bool ProcessAlive(DWORD pid)
{
    if (pid == 0)
        return true;
    HANDLE process = OpenProcess(SYNCHRONIZE, FALSE, pid);
    if (!process)
        return false;
    const bool alive = WaitForSingleObject(process, 0) != WAIT_OBJECT_0;
    CloseHandle(process);
    return alive;
}
}
#endif

int RunApplication(int argc, char* argv[])
{
    g_config.LoadFromFile("config.ini");
    if (!g_config.ParseInternalArguments(argc, argv) && argc > 1)
        return 0;

#ifdef _WIN32
    EnableDpiAwareness();

    // The tray app signals these named events for graceful disable / live config reload.
    const DWORD selfPid = GetCurrentProcessId();
    const std::wstring stopEventName = L"CursorTrail.Stop." + std::to_wstring(selfPid);
    const std::wstring reloadEventName = L"CursorTrail.Reload." + std::to_wstring(selfPid);
    HANDLE stopEvent = CreateEventW(nullptr, TRUE, FALSE, stopEventName.c_str());
    HANDLE reloadEvent = CreateEventW(nullptr, FALSE, FALSE, reloadEventName.c_str());

    // In managed mode the tray app already started a watchdog that watches the
    // app process, so the engine must not start a second guard.
    SystemCursorHider cursorHider(g_config.hideSystemCursor,
                                  g_config.parentProcessId == 0);

    OsuOverlay overlay;
    if (!overlay.Initialize())
    {
        MessageBoxW(nullptr,
                    L"The OpenGL overlay could not start. Make sure the graphics driver "
                    L"supports OpenGL 3.3.",
                    L"Cursor Trail", MB_OK | MB_ICONERROR);
        return 1;
    }

    g_overlay = &overlay;
    g_mouseHook = SetWindowsHookExW(WH_MOUSE_LL, LowLevelMouseProc,
                                    GetModuleHandle(nullptr), 0);
    if (!g_mouseHook)
        MessageBoxW(nullptr, L"The mouse hook could not be installed. Disable Overlay in "
                             L"the tray menu to exit safely.",
                    L"Cursor Trail", MB_OK | MB_ICONWARNING);

    POINT initial = {};
    if (GetCursorPos(&initial))
        overlay.AddMousePoint(initial.x, initial.y);

    using Clock = std::chrono::steady_clock;
    auto frameDuration = FrameDurationFor(g_config.fpsCap);
    auto previous = Clock::now();
    auto nextFrame = previous;
    auto nextParentCheck = previous;
    const auto parentCheckInterval = std::chrono::milliseconds(1000);

    HANDLE waitHandles[2];
    DWORD waitHandleCount = 0;
    if (stopEvent) waitHandles[waitHandleCount++] = stopEvent;
    if (reloadEvent) waitHandles[waitHandleCount++] = reloadEvent;

    while (!overlay.ShouldClose())
    {
        const auto now = Clock::now();
        if (now >= nextFrame)
        {
            float dt = std::chrono::duration<float>(now - previous).count();
            previous = now;
            if (dt > 0.1f)
                dt = 0.1f;

            overlay.Update(dt);
            overlay.Render();
            nextFrame = now + frameDuration;
        }

        if (g_config.parentProcessId != 0 && now >= nextParentCheck)
        {
            nextParentCheck = now + parentCheckInterval;
            if (!ProcessAlive(static_cast<DWORD>(g_config.parentProcessId)))
                overlay.RequestClose();
        }

        const auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(
            nextFrame - Clock::now()).count();
        const DWORD waitMs = remaining > 0 ? static_cast<DWORD>((std::min)(remaining, 1LL)) : 0;
        const DWORD waitResult = MsgWaitForMultipleObjects(waitHandleCount, waitHandles, FALSE, waitMs, QS_ALLINPUT);

        if (stopEvent && waitResult == WAIT_OBJECT_0)
            overlay.RequestClose();
        else if (reloadEvent && waitResult == WAIT_OBJECT_0 + (stopEvent ? 1 : 0))
        {
            if (g_config.liveConfig)
            {
                Config loaded;
                loaded.liveConfig = true;
                loaded.parentProcessId = g_config.parentProcessId;
                if (loaded.LoadFromFile("config.ini"))
                {
                    g_config = loaded;
                    overlay.ApplyConfig();
                    cursorHider.SetEnabled(g_config.hideSystemCursor);
                    frameDuration = FrameDurationFor(g_config.fpsCap);
                    if (!g_config.enabled)
                        overlay.RequestClose();
                }
            }
        }

        MSG message = {};
        while (PeekMessage(&message, nullptr, 0, 0, PM_REMOVE))
        {
            if (message.message == WM_QUIT)
                overlay.RequestClose();
            TranslateMessage(&message);
            DispatchMessage(&message);
        }
    }

    if (g_mouseHook)
    {
        UnhookWindowsHookEx(g_mouseHook);
        g_mouseHook = nullptr;
    }
    g_overlay = nullptr;
    if (stopEvent)
    {
        CloseHandle(stopEvent);
        stopEvent = nullptr;
    }
    if (reloadEvent)
    {
        CloseHandle(reloadEvent);
        reloadEvent = nullptr;
    }
    overlay.Cleanup();
    return 0;
#else
    std::cout << "The OpenGL cursor overlay is only supported on Windows." << std::endl;
    return 0;
#endif
}

#ifdef _WIN32
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    int argc = 0;
    std::vector<std::string> args = CommandLineArguments(argc);
    std::vector<char*> argv;
    argv.reserve(args.size());
    for (std::string& arg : args)
        argv.push_back(arg.data());

    return RunApplication(argc, argv.data());
}
#else
int main(int argc, char* argv[])
{
    return RunApplication(argc, argv);
}
#endif
