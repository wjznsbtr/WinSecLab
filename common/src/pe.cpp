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

	//判断e_lfanew范围，必须涵盖到可选头的magic
	if (dosHeader_->e_lfanew < 0 ||
		dosHeader_->e_lfanew + sizeof(DWORD)
		+ sizeof(IMAGE_FILE_HEADER) + sizeof(WORD) > buf_size)
		return false;
	
	//nt头签名
	DWORD* pntsign = reinterpret_cast<DWORD*>(buffer_.data() + dosHeader_->e_lfanew);
	if (*pntsign != IMAGE_NT_SIGNATURE) return false;

	//文件头
	fileHeader_ = reinterpret_cast<IMAGE_FILE_HEADER*>(
		reinterpret_cast<BYTE*>(pntsign) + sizeof(DWORD));

	//得到magic
	magic_ = *(reinterpret_cast<const WORD*>(
		reinterpret_cast<const BYTE*>(fileHeader_) + sizeof(IMAGE_FILE_HEADER)
		));
	if (magic_ == IMAGE_NT_OPTIONAL_HDR64_MAGIC)
	{
		if (buf_size < dosHeader_->e_lfanew + sizeof(IMAGE_NT_HEADERS64)) return false;
		ntHeaders64_ = reinterpret_cast<IMAGE_NT_HEADERS64*>(buffer_.data() + dosHeader_->e_lfanew);
		optionalHeader64_ = &ntHeaders64_->OptionalHeader;
	}
	else if (magic_ == IMAGE_NT_OPTIONAL_HDR32_MAGIC)
	{
		if (buf_size < dosHeader_->e_lfanew + sizeof(IMAGE_NT_HEADERS32)) return false;
		ntHeaders32_ = reinterpret_cast<IMAGE_NT_HEADERS32*>(buffer_.data() + dosHeader_->e_lfanew);
		optionalHeader32_ = &ntHeaders32_->OptionalHeader;
	}
	else
	{
		return false;
	}

	//sectionHeader_
	sectionHeader_ = reinterpret_cast<const IMAGE_SECTION_HEADER*>(
		reinterpret_cast<const BYTE*>(fileHeader_)
		+ sizeof(IMAGE_FILE_HEADER)
		+ fileHeader_->SizeOfOptionalHeader
		);
	return true;
}

BOOL PEFile::RvaToFoa(DWORD rva, PDWORD foa) const
{
	if (foa == nullptr) return FALSE;
	if (magic_ == IMAGE_NT_OPTIONAL_HDR64_MAGIC)
	{
		if (rva < optionalHeader64_->SizeOfHeaders
			|| optionalHeader64_->FileAlignment == optionalHeader64_->SectionAlignment)
		{
			*foa = rva;
			return TRUE;
		}
	}
	else if (magic_ == IMAGE_NT_OPTIONAL_HDR32_MAGIC)
	{
		if (rva < optionalHeader32_->SizeOfHeaders
			|| optionalHeader32_->FileAlignment == optionalHeader32_->SectionAlignment)
		{
			*foa = rva;
			return TRUE;
		}
	}
	else return FALSE;
	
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

