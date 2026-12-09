#pragma once
#include <Windows.h>
#include <vector>
#include <string>

using QWORD = unsigned long long;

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
	const IMAGE_DOS_HEADER* DosHeader() const { return dosHeader_; }

	const IMAGE_NT_HEADERS* NtHeaders() const { return ntHeaders_; }
	const IMAGE_FILE_HEADER* FileHeaders() const { return fileHeader_; }
	const IMAGE_OPTIONAL_HEADER* OptionalHeader() const { return optionalHeader_; }

	const IMAGE_SECTION_HEADER* SectionHeader() const { return sectionHeader_; }

	//RVA to FOA
	BOOL RvaToFoa(DWORD rva, PDWORD foa) const;
	const BYTE* FoaToPtr(DWORD foa) const;
	//错误码处理
	DWORD getLastErrorCode() const { return lastError_; }
	const std::wstring& getLastErrorApi() const { return lastErrorApi_; };

private:
	
	//文件缓冲区
	std::vector<BYTE> buffer_;

	//PE文件头及magic
	const IMAGE_DOS_HEADER* dosHeader_ = nullptr;
	const IMAGE_NT_HEADERS* ntHeaders_ = nullptr;
	const IMAGE_FILE_HEADER* fileHeader_ = nullptr;
	const IMAGE_OPTIONAL_HEADER* optionalHeader_ = nullptr;
	const IMAGE_SECTION_HEADER* sectionHeader_ = nullptr;
	WORD magic_ = 0;
	bool valid_ = false;

	DWORD lastError_ = 0;
	std::wstring lastErrorApi_;
	bool Validate();
};

//工具函数


const char* MachineToString(WORD machine);

const char* SubsystemToString(WORD subsystem);

