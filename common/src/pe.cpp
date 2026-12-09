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
		lastError_ = GetLastError();
		lastErrorApi_ = L"CreateFileW";
		valid_ = false;
		return;
	}

	unsigned filesize = GetFileSize(hFile,nullptr);
	if (filesize == INVALID_FILE_SIZE)
	{
		lastError_ = GetLastError();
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
		lastError_ = GetLastError();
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

	fileHeader_ = &ntHeaders_->FileHeader;
	optionalHeader_ = &ntHeaders_->OptionalHeader;

	magic_ = ntHeaders_->OptionalHeader.Magic;

	//sectionHeader_
	sectionHeader_ = reinterpret_cast<const IMAGE_SECTION_HEADER*>(
		reinterpret_cast<const BYTE*>(&ntHeaders_->OptionalHeader)
		+ ntHeaders_->FileHeader.SizeOfOptionalHeader
		);

	

	return true;
}

BOOL PEFile::RvaToFoa(DWORD rva, PDWORD foa) const
{
	if (foa == nullptr) return FALSE;
	if (rva < optionalHeader_->SizeOfHeaders || optionalHeader_->FileAlignment == optionalHeader_->SectionAlignment)
	{
		*foa = rva;
		return TRUE;
	}
	for (int i = 0; i < fileHeader_->NumberOfSections; i++)
	{
		if (sectionHeader_[i].VirtualAddress <= rva && rva <= sectionHeader_[i].VirtualAddress + sectionHeader_[i].Misc.VirtualSize)
		{
			*foa = sectionHeader_[i].PointerToRawData + rva - sectionHeader_[i].VirtualAddress;
			return TRUE;
		}
	}
	return FALSE;
}

const BYTE* PEFile::FoaToPtr(DWORD foa) const
{
	return buffer_.data() + foa;
}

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

