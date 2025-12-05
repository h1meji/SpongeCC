#include "pch.h"

#include "sponge.h"

BOOL WINAPI DllMain(HINSTANCE hModule, DWORD dwReason, LPVOID lpReserved)
{
    if (dwReason == DLL_PROCESS_ATTACH)
    {
        Sponge::hModule = hModule;

        DisableThreadLibraryCalls(hModule);
        HANDLE hThread = CreateThread(nullptr, 0, Sponge::ThreadEntry, hModule, 0, nullptr);
        if (hThread)
            CloseHandle(hThread);
    }

    return 1;
}