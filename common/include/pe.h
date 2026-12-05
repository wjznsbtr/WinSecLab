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
	DWORD getLastErrorCode() const { return lastError_; }
	const std::wstring& getLastErrorApi() const { return lastErrorApi_; };

private:
	std::vector<BYTE> buffer_;
	const IMAGE_DOS_HEADER* dosHeader_ = nullptr;
	const IMAGE_NT_HEADERS* ntHeaders_ = nullptr;
	bool valid_ = false;

	DWORD lastError_ = 0;
	std::wstring lastErrorApi_;
	bool Validate();
};

//Tool Functions

const char* MachineToString(WORD machine);

const char* SubsystemToString(WORD subsystem);
