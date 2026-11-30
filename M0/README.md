# 项目介绍
| 编号 | 小项目 | 要练的点 | 验收标准（客观判据） | 产出物 |
|---|---|---|---|---|
| 0.1 | 纯 Win32 窗口（不用资源文件） | `WNDCLASSEX` / `RegisterClassEx` / `CreateWindowEx` / `GetMessage` / `TranslateMessage` / `DispatchMessage` | 程序能跑；**用 3 句话 + 一张截图说明 `GetMessage` 返回 0 与 -1 的区别**（0 = `WM_QUIT`，-1 = 出错需查 `GetLastError`，且此时消息内容未定义） | 源码 |

# 源码
```cpp
#include <Windows.h>
#include <cstdarg>
#include <vector>

#pragma comment(linker, \
    "/manifestdependency:\"type='win32' " \
    "name='Microsoft.Windows.Common-Controls' " \
    "version='6.0.0.0' " \
    "processorArchitecture='*' " \
    "publicKeyToken='6595b64144ccf1df' " \
    "language='*'\"")
//上面这部分是之前创建Dlg时留下的，让对话框渲染成win11风格


void print(const wchar_t* format, ...)
{
	va_list args;

	va_start(args, format);
	int length = _vscwprintf(format, args);
	va_end(args);

	if (length < 0)
		return;

	std::vector<wchar_t> buffer(length + 1);

	va_start(args, format);
	vswprintf_s(buffer.data(), buffer.size(), format, args);
	va_end(args);

	OutputDebugStringW(buffer.data());
	OutputDebugStringW(L"\n");
}

LRESULT CALLBACK Wndproc(
	HWND hWnd,
	UINT uMsg,
	WPARAM wParam,
	LPARAM lParam
)
{
	switch (uMsg)
	{
	case WM_CREATE:
		MessageBoxW(hWnd, L"创建成功", L"Norice", MB_OK);
		return 0;
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	default:
		return DefWindowProcW(hWnd, uMsg, wParam, lParam);
	}
	return 0;
}

int WINAPI WinMain(
	HINSTANCE hInstance,
	HINSTANCE hPreInstance,
	LPSTR lpCmdline,
	int nShowCmd
)
{
	WNDCLASSW wndcls{};
	wndcls.style = CS_HREDRAW | CS_VREDRAW;
	wndcls.hInstance = hInstance;
	wndcls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	wndcls.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
	wndcls.lpszClassName = L"MYW";
	wndcls.lpfnWndProc = Wndproc;

	if (!RegisterClassW(&wndcls)) return 1;

	HWND hwnd = CreateWindowW(
		wndcls.lpszClassName,
		L"My Window",
		WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT,
		CW_USEDEFAULT,
		800,
		600,
		nullptr,
		nullptr,
		wndcls.hInstance,
		nullptr);

	if (!hwnd) return 1;
	ShowWindow(hwnd, nShowCmd);
	UpdateWindow(hwnd);

	MSG msg{};
	BOOL bRet;

	while ((bRet = GetMessage(&msg, hwnd, 0, 0)) != 0)
	{
		if (bRet == -1)
		{

			DWORD err = GetLastError();
			print(L"GetMessage failed and error code is %#x", err);
			return 1;
		}
		else
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}
	return static_cast<int>(msg.wParam);
}
```
GetMessage返回0会发生`WM_QUIT`消息，这个消息经过`DefWindowProcW`处理后产生`WM_DESTROY`消息，最后经由`PostQuitMessage`程序正常退出\
返回-1则表示出现错误，需要调用`GetLastError`查询错误代码。\
为了便于观测，这里人为创造了一个错误，就是把窗口句柄填入GetMessage的第二个参数，窗口销毁后，可以得到错误码为0x578，代表无效的窗口句柄(`ERROR_INVALID_MENU_HANDLE`)。
![Img 639316518122735953](images/img_639316518122735953.png)
###### 第一次知道BOOL在WINAPI里代表int值，可以包含-1，之前以为只有0和1。还有我在VS里创建这个解决方案花了很大精力，不仅要改输出目录中间目录，还得想怎么把目录树创建得更简洁一点（解决方案-按Mn分类-项目），但最终还不如堆叠几十个项目省事