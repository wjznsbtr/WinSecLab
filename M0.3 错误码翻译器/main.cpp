#include <Windows.h>
#include "include/error.h"
int WINAPI WinMain(
	HINSTANCE hInstance,
	HINSTANCE hPrevInstance,
	LPSTR     lpCmdLine,
	int       nShowCmd
)
{
    HANDLE h = CreateFileW(L"绝对不存在的文件.txt", GENERIC_READ, 0, nullptr,
        OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        OutputLastError(L"CreateFileW");
    else
        CloseHandle(h);

    return 0;
}