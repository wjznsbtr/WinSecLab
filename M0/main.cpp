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