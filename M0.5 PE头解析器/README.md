# 项目介绍
| 编号 | 小项目 | 要练的点 | 验收标准（客观判据） | 产出物 |
|---|---|---|---|---|
| 0.5 | PE 头解析器 | `IMAGE_DOS_HEADER` → `e_lfanew` → `IMAGE_NT_HEADERS`（`FileHeader` / `OptionalHeader`） | 打印 `Machine`、`NumberOfSections`、`AddressOfEntryPoint`、`ImageBase`、`SizeOfImage`、`Subsystem` | `common/pe.cpp` |\

# 源码
pe.h
```cpp
#pragma once
#include <Windows.h>
#include <vector>
#include <string>

class PEFile
{
public:
	explicit PEFile(const std::wstring& path);

	//禁用拷贝，避免悬空指针
	PEFile(const PEFile&) = delete;
	PEFile& operator=(const PEFile&) = delete;
	PEFile(PEFile&&) = default;

	//合法性检验
	bool IsValid() const { return valid_; };

	//各头部解析
	const IMAGE_DOS_HEADER* DosHeader() const { return dosHeader_; };
	const IMAGE_NT_HEADERS* NtHeaders() const { return ntHeaders_; };
	const IMAGE_FILE_HEADER& FileHeaders() const { return ntHeaders_->FileHeader; };
	const IMAGE_OPTIONAL_HEADER& OptionalHeader() const { return ntHeaders_->OptionalHeader; };

	const IMAGE_SECTION_HEADER* SectionHeaderBase() const
	{
		return reinterpret_cast<const IMAGE_SECTION_HEADER*>(
			reinterpret_cast<const BYTE*>(&ntHeaders_->OptionalHeader)
			+ ntHeaders_->FileHeader.SizeOfOptionalHeader
			);
	}

	//错误码处理
	
	const std::wstring& getLastErrorApi() const { return lastErrorApi_; };

private:
	std::vector<BYTE> buffer_;
	const IMAGE_DOS_HEADER* dosHeader_ = nullptr;
	const IMAGE_NT_HEADERS* ntHeaders_ = nullptr;
	bool valid_ = false;

	
	std::wstring lastErrorApi_;
	bool Validate();
};
```

pe.cpp
```cpp
#include "pe.h"
PEFile::PEFile(const std::wstring& path)
{
	//打开PE文件
	HANDLE hFile = CreateFileW(
		path.data(),
		GENERIC_READ,
		FILE_SHARE_READ,
		nullptr,
		OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL,
		nullptr
		);
	if (hFile == INVALID_HANDLE_VALUE)
	{
		
		lastErrorApi_ = L"CreateFileW";
		valid_ = false;
		return;
	}

	unsigned filesize = GetFileSize(hFile,nullptr);
	if (filesize == INVALID_FILE_SIZE) {
		lastErrorApi_ = L"GetFileSize";
		valid_ = false;
		CloseHandle(hFile);
		return;
	}
	buffer_.resize(filesize);
	//读取PE文件
	DWORD bytesRead = 0;
	BOOL read = ReadFile(hFile, buffer_.data(), filesize, &bytesRead, nullptr);
	if (read == FALSE)
	{
		
		lastErrorApi_ = L"ReadFile";
		valid_ = false;
		CloseHandle(hFile);
		return;
	}
	
	//关闭句柄
	CloseHandle(hFile);

	//检查合法性
	valid_ = Validate();
}

bool PEFile::Validate()
{
	//buffer size
	size_t buf_size = buffer_.size();
	if (buf_size < sizeof(IMAGE_DOS_HEADER)) return false;
	
	//e_magic
	dosHeader_ = reinterpret_cast<IMAGE_DOS_HEADER*>(buffer_.data());
	if (dosHeader_->e_magic != IMAGE_DOS_SIGNATURE) return false;
	
	//e_lfanew
	if (buf_size < (size_t)dosHeader_->e_lfanew + sizeof(IMAGE_NT_HEADERS)) return false;
	
	//ntHeaders_->Signature
	ntHeaders_ = reinterpret_cast<IMAGE_NT_HEADERS*>(buffer_.data() + dosHeader_->e_lfanew);
	if (ntHeaders_->Signature != IMAGE_NT_SIGNATURE) return false;

	//x32/x64

	return true;
}
```
这部分代码还是稍微有点复杂的，主要思想是通过dos头和nt头的结构体去定位各成员的位置，其中涉及到很多类型转换，以及错误码的处理。\
首先是PEFile类的设计，构造函数负责读取文件，然后调用Validate检验合法性，同时读取dos/nt头地址。
然后对外提供几个查询接口，以便外部代码获取PE文件基本信息。
但其中关于错误码的部分还有待完善，因为GetLastError被我封装进我写的错误码翻译函数了，然而调用此函数时有可能错误码已经被替换掉了，所以后面打算修改一下。

---
上文错误码翻译函数参数稍微调整了一下，新加了错误码，这样外部代码需要显示调用GetLastError，可以有效防止错误码被新错误覆盖。\
今天又把Machine和Subsystem字段优化了一下，从打印字节变成了字符串，可以直接显示类型名称
关键代码如下：
```cpp
const char* MachineToString(WORD machine)
{
	switch (machine)
	{
#define X_MACHINE(value,name) case value: return name;
		#include "machine_types.inc"
#undef X_MACHINE
	default: return "Unknown";
	}

}

const char* SubsystemToString(WORD subsystem)
{
	switch (subsystem)
	{
#define X_SUBSYSTEM(value,name) case value: return name;
		#include "subsystems.inc"
#undef X_MACHINE
	default: return "Unknown";
	}
}
```
这里使用的是X-Macro技术，包含以下两步：
1. 在相应文件中定义如下内容
```cpp
X(IMAGE_FILE_MACHINE_I386,  "x86 (I386)")
X(IMAGE_FILE_MACHINE_AMD64, "x64 (AMD64)")
X(IMAGE_FILE_MACHINE_ARM64, "ARM64")
```
2. 预处理器会把`X_SUBSYSTEM`这个宏展开，类似于
```cpp
case IMAGE_FILE_MACHINE_I386: return "x86 (I386)";
case IMAGE_FILE_MACHINE_AMD64: return "x64 (AMD64)";
case IMAGE_FILE_MACHINE_ARM64: return "ARM64";
```
简而言之，就是利用了预处理器的文本替换功能

这一部分做到这里基本上算完结了，其实这部分说难也难，说不难也不难。
难点在于怎么设计PEFile类以保证文件资源能够正常释放，避免内存泄漏；
不难的地方在于核心原理就是拿结构体去定位各字段名，没有什么复杂的技术。