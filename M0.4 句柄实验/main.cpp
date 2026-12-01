#include <Windows.h>
#include "error.h"
int WINAPI WinMain(
    HINSTANCE hInstance,
    HINSTANCE hPrevInstance,
    LPSTR     lpCmdLine,
    int       nShowCmd
)
{
    DWORD pid = GetCurrentProcessId();
    const size_t n = 5;
    HANDLE hfile[n];
    for (size_t i = 0; i < n; i++)
    {
        hfile[i] = CreateFileW(
            L"D:\\APP\\解决方案\\WinSecLab\\M0.4 句柄实验\\M0.4 句柄实验.vcxproj",
            GENERIC_READ,
            FILE_SHARE_READ,
            nullptr,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            nullptr
        );
        Dbgprint(L"[PID=%lu] open #%d -> hFile = %p\n", pid, i, hfile[i]);
    }

    MessageBoxW(NULL, L"按确定继续", L"pause", MB_OK);
    
    for (size_t i = 0; i < n; i++)
        if (hfile[i] != INVALID_HANDLE_VALUE) CloseHandle(hfile[i]);
    return 0;
}