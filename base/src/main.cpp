#include "pch.h"

#include "util/logger.h"

static HMODULE g_hModule = nullptr;

void _main()
{
    while (true)
    {
        if (GetAsyncKeyState(VK_END) & 0x8000)
        {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    Logger::GetInstance()->Shutdown();
    FreeLibraryAndExitThread(g_hModule, 0);
}

BOOL WINAPI DllMain(HINSTANCE hModule, DWORD dwReason, LPVOID lpReserved)
{
    if (dwReason == DLL_PROCESS_ATTACH)
    {
        g_hModule = hModule;
        DisableThreadLibraryCalls(hModule);
        HANDLE hThread = CreateThread(nullptr, 0, reinterpret_cast<LPTHREAD_START_ROUTINE>(_main), hModule, 0, nullptr);
        if (hThread)
            CloseHandle(hThread);
    }

    return 1;
}