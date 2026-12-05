#pragma once
#include <Windows.h>

//基于OutputDebugStringW的函数，类似printf
void Dbgprint(LPCWSTR format, ...);

//用于窗口程序
void OutputLastError(LPCWSTR apiName,DWORD err);

//用于console的版本
void PrintLastError(LPCWSTR apiName,DWORD err);