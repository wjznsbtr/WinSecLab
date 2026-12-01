# 项目介绍
| 编号 | 小项目 | 要练的点 | 验收标准（客观判据） | 产出物 |
|---|---|---|---|---|
| 0.3 | **错误码翻译器（复用率最高，第一个做成静态库）** | `GetLastError` / `FormatMessage` / `LocalFree` | 封装 `void PrintWin32Error(LPCTSTR apiName)`，任何 API 失败能一行打印出人类可读原因；后续**所有项目**统一调用它 | `common/error.cpp` |

# 源码
## 静态库
### error.h
```cpp
#pragma once
#include <Windows.h>

//基于OutputDebugStringW的函数，类似printf
void Dbgprint(LPCWSTR format, ...);

//用于窗口程序
void OutputLastError(LPCWSTR apiName);

//用于console的版本
void PrintLastError(LPCWSTR apiName);
```
### error.cpp
```cpp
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
    Dbgprint(L"[%s] 失败，错误码 %#lx：%s\n",
        apiName, err, buf ? (LPCWSTR)buf : L"(无描述)");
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
    wprintf(L"[%s] 失败，错误码 %#lx：%s\n",
        apiName, err, buf ? (LPCWSTR)buf : L"(无描述)");
    if (buf) LocalFree(buf);
}
```
## 测试代码
用于窗口程序
```cpp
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
```
用于命令行程序
```cpp
#include "error.h"
#include <windows.h>

int main()
{
    HANDLE h = CreateFileW(L"绝对不存在的文件.txt", GENERIC_READ, 0, nullptr,
        OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        PrintLastError(L"CreateFileW");
    else
        CloseHandle(h);

    return 0;
}
```
写了一个错误码翻译器，api有两个版本，一个用于控制台输出，另一个用于窗口程序。错误码用的是第一个项目的0x578

接着是封装成静态链接库，配置这个项目也是非常麻烦的过程。\
一方面配置输出目录，需要找到这几个宏\
`MSBuildProjectDirectory`表示项目所在目录\
`PreferredToolArchitecture`表示架构，本项目是x64\
`Configuration`表示Debug/Release模式

![Img](Images/img_639317366360816709.png)
此外不使用它自带的预编译头。\
还有为了让工程更加规范，添加了include目录和src目录

新项目使用方法:
1. 添加对common项目的引用
2. 如图所示，添加相应包含目录\
![Img 639317374742905782](Images/img_639317374742905782.png)

好在最后两个项目两种模式下都测试成功了\
`[CreateFileW] 失败，错误码 0x2：系统找不到指定的文件。`

:warning: :warning: :warning:\
但真的成功了吗，控制台程序并没有输出完整
![Img 639317388039934013](Images/img_639317388039934013.png)
后来询问AI可知，这是一个经典C运行时的问题\

首先需要明确 **流** 是什么\
比如stdout，就是一个缓冲区对象。C运行时会把我们想要输出的内容放到这个缓冲区攒起来，攒够了或者碰到换行符，才往控制台输出。这样做是为了减少系统调用次数。\
然后流的方向就是 这个缓冲区只能装一种尺寸的字符
- 装 1 字节的 → 窄方向 （byte-oriented）
- 装 2 字节的 → 宽方向 （wide-oriented）
- 还没装过任何东西 → 未绑定 （unoriented）

然而方向只能定一次，由于VS 调试器有时会抢先往`stdout` 写一些内部信息（比如进程启动日志），那就算你`main` 里先调了`wprintf` 也没用——方向已经被锁死了。\
所以下面的方法就是绕过CRT层，直接调用系统API`WriteConsole`\

修改后代码如下
```cpp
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
```