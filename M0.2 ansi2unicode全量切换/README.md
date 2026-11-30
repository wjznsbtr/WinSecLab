# 项目介绍
| 编号 | 小项目 | 要练的点 | 验收标准（客观判据） | 产出物 |
|---|---|---|---|---|
| 0.2 | ANSI → Unicode 全量切换 | 字符集、`W`/`A` 后缀、`MultiByteToWideChar` / `WideCharToMultiByte` | 项目属性里字符集设为「使用 Unicode 字符集」，全代码 `TCHAR`/`wchar_t`；能在 3 句话内解释「为什么安全工具里的字符串常是 wide」（内核与多数 `Nt*` 接口以 `UNICODE_STRING` 为准，A 版 API 内部要转换，hook 时对不上） | 源码 |

首先AI提的需求没看明白，最开始的理解是调用这两个API完成ANSI和Unicode字符串之间的转换，然后API的W版本和A版本导致的乱码问题。\
后来又问了一遍，ai给了这样一个清单
![Img 639316654830958102](Images/img_639316654830958102.png)

第一个可以用MessageBoxA/W得出，因为之前遇到过，所以这里不赘述
双调用和代码页差异代码如下
```cpp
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
	

	char c[] = "你好世界\n";

	print(L"strlen = %d\n%hs\n",strlen(c), c);

	int ret = MultiByteToWideChar(CP_ACP,0,c, -1,NULL,0);
	PWCHAR wstr = (PWCHAR)malloc(ret * sizeof(wchar_t));
	MultiByteToWideChar(CP_ACP, 0, (LPCCH)&c, -1, wstr, ret);

	print(L"%s\n", wstr);

	//ai给的测试代码，用于测试是否转换正确
	OutputDebugStringW(L"码点:");
	for (int i = 0; wstr[i]; ++i) {
		wchar_t tmp[16];
		swprintf_s(tmp, L" U+%04X", wstr[i]);
		OutputDebugStringW(tmp);
	}
	OutputDebugStringW(L"\n");

	free(wstr);
	return 0;
}
```
发现都是乱码，strlen = 13说明c存的是UTF-8字节，因此正确代码页应该是CP_UTF8
![Img 639316672616188878](Images/img_639316672616188878.png)
改正后如下：(后边加了输出码点的功能)
```cpp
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
```
其他两个还没遇到，暂时先放一放