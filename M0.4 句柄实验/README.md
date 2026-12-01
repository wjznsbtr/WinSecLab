# 项目介绍
| 编号 | 小项目 | 要练的点 | 验收标准（客观判据） | 产出物 |
|---|---|---|---|---|
| 0.4 | 句柄实验 | 打开文件 / 进程后打印句柄值，多次打开对比 | 能说明「句柄是进程私有句柄表的索引，不是指针」；能解释为什么必须「句柄值 + 进程 ID」才能定位对象（句柄值在另一进程里无意义） | 源码 + 3 句说明 |

# 源码
```cpp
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
            L"D:\\APP\\解决方案\\WinSecLab\\M0.4 句柄实验\\README.md", //可换成vcxproj文件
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
```
DebugView输出
```cs
Debug:      README.md
[PID=21364] open #0 -> hFile = 00000000000000E8
[PID=21364] open #1 -> hFile = 00000000000000F0
[PID=21364] open #2 -> hFile = 00000000000000F4
[PID=21364] open #3 -> hFile = 00000000000000F8
[PID=21364] open #4 -> hFile = 00000000000000FC

Release:    vcxproj文件
[PID=43292] open #0 -> hFile = 00000000000000F0
[PID=43292] open #1 -> hFile = 00000000000000F8
[PID=43292] open #2 -> hFile = 00000000000000FC
[PID=43292] open #3 -> hFile = 0000000000000100
[PID=43292] open #4 -> hFile = 0000000000000104

```
1. 句柄是进程私有句柄表的索引，不是指针\
用DebugView可以观察到，句柄是一个小数字，然后依次递增4，而不是一个很大的看起来像六十四位地址的数字。
说明这是一个索引值，也就是进程句柄表的索引。
2. 为什么必须「句柄值 + 进程 ID」才能定位对象（句柄值在另一进程里无意义）\
回答这个问题，就是要看同一个句柄能不能跨进程用\
&nbsp;&nbsp;&nbsp;&nbsp;具体操作是把同一个 exe 启动两次（两个独立进程），利用上面 MessageBoxW 暂停的间隙，在第一个实例还没退出时，再运行一次第二个实例，用 DebugView 看输出。\
&nbsp;&nbsp;&nbsp;&nbsp;为了使效果更直观，可以替换源码中的文件，比如Debug模式下打开README.md文件，Release模式下打开vcxproj文件\
对于同一个句柄值，例如0xF0：
```cs
[PID=21364] open #1 -> hFile = 00000000000000F0
[PID=43292] open #0 -> hFile = 00000000000000F0
```
它在不同进程中指向的文件对象并不一样，因此同一句柄值在另一进程毫无意义，所以需要进程ID+句柄才能定位对象