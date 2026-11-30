#include <Windows.h>
#include <cstdarg>
#include <vector>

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

int WINAPI WinMain(
	HINSTANCE hInstance,
	HINSTANCE hPreInstance,
	LPSTR lpCmdline,
	int nShowCmd
)
{
	

	char c[] = u8"你好世界\n";

	print(L"strlen = %d\n%hs\n",strlen(c), c);

	int ret = MultiByteToWideChar(CP_UTF8,0,c, -1,NULL,0);
	PWCHAR wstr = (PWCHAR)malloc(ret * sizeof(wchar_t));
	MultiByteToWideChar(CP_UTF8, 0, (LPCCH)&c, -1, wstr, ret);

	print(L"%s\n", wstr);

	//ai给的测试代码，用于测试是否转换正确
	OutputDebugStringW(L"码点:");
	for (int i = 0; wstr[i]; ++i) {
		wchar_t tmp[16];
		swprintf_s(tmp, L" U+%04X", wstr[i]);
		OutputDebugStringW(tmp);
	}
	OutputDebugStringW(L"\n");

	//转回去
	int back = WideCharToMultiByte(CP_UTF8, 0, wstr, -1, NULL, 0, NULL, NULL);
	std::vector<char> buf(back);
	WideCharToMultiByte(CP_UTF8, 0, wstr, -1, buf.data(), back, NULL, NULL);

	print(L"回程相同 = %s", memcmp(buf.data(), c, strlen(c) + 1) == 0 ? L"是" : L"否");

	free(wstr);
	return 0;
}