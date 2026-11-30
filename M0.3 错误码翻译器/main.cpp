#include <Windows.h>
#include <strsafe.h>
#include <tchar.h>

void print(LPCWSTR format, ...)
{
    WCHAR outbuff[1024] = { 0 };
    va_list args;
    va_start(args, format);
    StringCchVPrintfW(outbuff, _countof(outbuff), format, args);
    va_end(args);
    OutputDebugStringW(outbuff);
}


void OutputLastError(LPCWSTR apiName)
{
    DWORD err = GetLastError();
    LPVOID buf = nullptr;
    FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM
        | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, err, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        (LPTSTR)&buf, 0, nullptr);
    print(L"[%s] 失败，错误码 %#x：%s\n",
        apiName, err, buf ? (LPCTSTR)buf : L"(无描述)");
    if (buf) LocalFree(buf);
}

//用于console的版本
void PrintLastError(LPCWSTR apiName)
{
    DWORD err = GetLastError();
    LPVOID buf = nullptr;
    FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM
        | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, err, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        (LPTSTR)&buf, 0, nullptr);
    _tprintf(L"[%s] 失败，错误码 %#x：%s\n",
        apiName, err, buf ? (LPCTSTR)buf : L"(无描述)");
    if (buf) LocalFree(buf);
}

int WINAPI WinMain(
	HINSTANCE hInstance,
	HINSTANCE hPrevInstance,
	LPSTR     lpCmdLine,
	int       nShowCmd
)
{
	
	return 0;
}