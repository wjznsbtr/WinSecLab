#include "error.h"
#include <strsafe.h>
#include <cstdarg>

void Dbgprint(LPCWSTR format, ...)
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
        (LPWSTR)&buf, 0, nullptr);
    Dbgprint(L"[%s] 失败，错误码 %#lx：%s\n",apiName, err, buf ? (LPCWSTR)buf : L"(无描述)");
    if (buf) LocalFree(buf);
}

void PrintLastError(LPCWSTR apiName)
{
    DWORD err = GetLastError();
    LPVOID buf = nullptr;
    FormatMessage(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM
        | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, err, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        (LPWSTR)&buf, 0, nullptr);
    //wprintf(L"[%s] 失败，错误码 %#lx：%s\n",apiName, err, buf ? (LPCWSTR)buf : L"(无描述)");

    WCHAR line[512];
    StringCchPrintfW(line, _countof(line), L"[%s] 失败，错误码 %#lx：%s\n", apiName, err, buf ? (LPCWSTR)buf : L"(无描述)");

    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD written = 0;
    if (out != INVALID_HANDLE_VALUE)
        WriteConsoleW(out, line, (DWORD)wcslen(line), &written, nullptr);

    if (buf) LocalFree(buf);
}