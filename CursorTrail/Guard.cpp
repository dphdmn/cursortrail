#ifdef _WIN32

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <shellapi.h>

#include <string>
#include <vector>

#include "CursorRestore.h"

#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "shell32.lib")

namespace
{
DWORD ParentProcessId()
{
    int count = 0;
    LPWSTR* args = CommandLineToArgvW(GetCommandLineW(), &count);
    if (!args)
        return 0;

    DWORD pid = 0;
    for (int i = 0; i < count; ++i)
    {
        const std::wstring arg(args[i]);
        if (arg == L"--parent-pid" && i + 1 < count)
        {
            try
            {
                pid = static_cast<DWORD>(std::stoul(args[i + 1]));
            }
            catch (...)
            {
                pid = 0;
            }
            break;
        }
    }

    LocalFree(args);
    return pid;
}
}

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    const DWORD pid = ParentProcessId();
    if (pid != 0)
    {
        // The tray app can enable/disable repeatedly. Only one watchdog is
        // needed per app process, so later launches exit immediately.
        const std::wstring mutexName = L"CursorTrail.Guard." + std::to_wstring(pid);
        HANDLE singleton = CreateMutexW(nullptr, TRUE, mutexName.c_str());
        if (singleton && GetLastError() == ERROR_ALREADY_EXISTS)
        {
            CloseHandle(singleton);
            return 0;
        }

        HANDLE parent = OpenProcess(SYNCHRONIZE, FALSE, pid);
        if (parent)
        {
            WaitForSingleObject(parent, INFINITE);
            CloseHandle(parent);
        }
        if (singleton)
            CloseHandle(singleton);
    }

    // The overlay cannot restore cursors if it was force-killed. This process
    // has a different executable name so Task Manager's "End task" on
    // CursorTrail.exe will not take the recovery watchdog down with it.
    CursorRestore::RestoreSystemCursors();
    return 0;
}

#endif // _WIN32
