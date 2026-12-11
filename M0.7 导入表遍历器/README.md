# 项目介绍
| 编号 | 小项目 | 要练的点 | 验收标准（客观判据） | 产出物 |
|---|---|---|---|---|
| 0.7 | **导入表遍历器** | `IMAGE_IMPORT_DESCRIPTOR`、`OriginalFirstThunk` vs `FirstThunk`、`IMAGE_THUNK_DATA`、按序号导入（`IMAGE_ORDINAL_FLAG`） | 打印每个 DLL 及其函数名；**能说清 `OriginalFirstThunk`（INT，磁盘上的名字表）与 `FirstThunk`（IAT，加载后被地址覆盖）在磁盘和内存中的差异**——这是 6.1 IAT Hook 的直接前提 | 同 0.5 |

# 源码
main.cpp
```cpp
#include <print>
#include "pe.h"
#include "error.h"
void printPEinfo(const PEFile& pe)
{
    using std::print;
    const IMAGE_FILE_HEADER* fh = pe.FileHeaders();
    const IMAGE_SECTION_HEADER* sh = pe.SectionHeader();
    if (pe.Is64Bit() == TRUE)
    {
        const IMAGE_OPTIONAL_HEADER64* oh64 = pe.OptionalHeader64();

        //1定位nt头，已在pe.h/pe.cpp内部实现
        //2确认签名，找可选头，上边已经列出来了
        //3拿到节表结构体

        //导入目录入口
        const IMAGE_DATA_DIRECTORY& ImpDir = oh64->DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
        DWORD ImpRVA = ImpDir.VirtualAddress;
        DWORD ImpFOA = 0;
        if (pe.RvaToFoa(ImpRVA, &ImpFOA) == FALSE)
        {
            print("Failed to call RvaToFoa.\n");
            return;
        }
        const IMAGE_IMPORT_DESCRIPTOR* ImpDesc = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(pe.FoaToPtr(ImpFOA));


        int cnt = 0;
        const int maxCnt = ImpDir.Size / sizeof(IMAGE_IMPORT_DESCRIPTOR);
        
        while (ImpDesc != nullptr && cnt < maxCnt)
        {
            //获取描述符引用
            const IMAGE_IMPORT_DESCRIPTOR d = ImpDesc[cnt];

            //先判空，否则后面都是徒劳无功
            if (d.OriginalFirstThunk == 0 &&
                d.TimeDateStamp == 0 &&
                d.ForwarderChain == 0 &&
                d.Name == 0 &&
                d.FirstThunk == 0)
            {
                break;
            }

            //转换为name的FOA
            DWORD dllNameFOA = 0;
            if (pe.RvaToFoa(d.Name, &dllNameFOA) == FALSE)
            {
                print("Failed to call RvaToFoa.\n");
                return;
            }

            //转换为OriginalFirstThunk的FOA
            DWORD OFTFOA = 0;
            if (pe.RvaToFoa(d.OriginalFirstThunk, &OFTFOA) == FALSE)
            {
                print("Failed to call RvaToFoa.\n");
                return;
            }

            //得到name
            const char* dllName = reinterpret_cast<const char*>(pe.FoaToPtr(dllNameFOA));
            print("DLL name[{}]: {}\n", cnt, dllName);

            //得到OriginalFirstThunk
            const QWORD* OFT = reinterpret_cast<const QWORD*>(pe.FoaToPtr(OFTFOA));
            int count = 0;
            print("Original first thunk:\n");
            while (OFT != nullptr)
            {
                const QWORD oft = OFT[count];
                if (oft == 0) break;
                if (IMAGE_SNAP_BY_ORDINAL64(oft))
                {
                    print("Order: {:#018x}\n", IMAGE_ORDINAL64(oft));
                    //去对应dll导出表里找
                    count++;
                    continue;
                }
                DWORD oftfoa = 0;
                if (pe.RvaToFoa(oft & 0xffffffff, &oftfoa) == FALSE)
                {
                    print("Failed to call RvaToFoa\n");
                    continue;
                }
                const IMAGE_IMPORT_BY_NAME* impbyn = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(pe.FoaToPtr(oftfoa));
                const char* APIname = reinterpret_cast<const char*>(reinterpret_cast<const BYTE*>(impbyn) + sizeof(WORD));
                print("Addr: {:#018x} | ", oft);
                print("Hint: {:#05x} | ", impbyn->Hint);
                print("API name[{}]: {:s}\n", count, APIname);
                count++;
            }
            ++cnt;
        }
    }
    else if (pe.Is64Bit() == FALSE)
    {
        const IMAGE_OPTIONAL_HEADER32* oh32 = pe.OptionalHeader32();

        //1定位nt头，已在pe.h/pe.cpp内部实现
        //2确认签名，找可选头，上边已经列出来了
        //3拿到节表结构体

        //导入目录入口
        const IMAGE_DATA_DIRECTORY& ImpDir = oh32->DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
        DWORD ImpRVA = ImpDir.VirtualAddress;
        DWORD ImpFOA = 0;
        if (pe.RvaToFoa(ImpRVA, &ImpFOA) == FALSE)
        {
            print("Failed to call RvaToFoa.\n");
            return;
        }
        const IMAGE_IMPORT_DESCRIPTOR* ImpDesc = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(pe.FoaToPtr(ImpFOA));


        int cnt = 0;
        const int maxCnt = ImpDir.Size / sizeof(IMAGE_IMPORT_DESCRIPTOR);

        while (ImpDesc != nullptr && cnt < maxCnt)
        {
            //获取描述符引用
            const IMAGE_IMPORT_DESCRIPTOR d = ImpDesc[cnt];

            //先判空，否则后面都是徒劳无功
            if (d.OriginalFirstThunk == 0 &&
                d.TimeDateStamp == 0 &&
                d.ForwarderChain == 0 &&
                d.Name == 0 &&
                d.FirstThunk == 0)
            {
                break;
            }

            //转换为name的FOA
            DWORD dllNameFOA = 0;
            if (pe.RvaToFoa(d.Name, &dllNameFOA) == FALSE)
            {
                print("Failed to call RvaToFoa.\n");
                return;
            }

            //转换为OriginalFirstThunk的FOA
            DWORD OFTFOA = 0;
            if (pe.RvaToFoa(d.OriginalFirstThunk, &OFTFOA) == FALSE)
            {
                print("Failed to call RvaToFoa.\n");
                return;
            }

            //得到name
            const char* dllName = reinterpret_cast<const char*>(pe.FoaToPtr(dllNameFOA));
            print("DLL name[{}]: {}\n", cnt, dllName);

            //得到OriginalFirstThunk
            const DWORD* OFT = reinterpret_cast<const DWORD*>(pe.FoaToPtr(OFTFOA));
            int count = 0;
            print("Original first thunk:\n");
            while (OFT != nullptr)
            {
                const DWORD oft = OFT[count];
                if (oft == 0) break;
                if (IMAGE_SNAP_BY_ORDINAL32(oft))
                {
                    print("Order: {:#018x}\n", IMAGE_ORDINAL32(oft));
                    //去对应dll导出表里找
                    count++;
                    continue;
                }
                DWORD oftfoa = 0;
                if (pe.RvaToFoa(oft, &oftfoa) == FALSE)
                {
                    print("Failed to call RvaToFoa\n");
                    continue;
                }
                const IMAGE_IMPORT_BY_NAME* impbyn = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(pe.FoaToPtr(oftfoa));
                const char* APIname = reinterpret_cast<const char*>(reinterpret_cast<const BYTE*>(impbyn) + sizeof(WORD));
                print("Addr: {:#018x} | ", oft);
                print("Hint: {:#05x} | ", impbyn->Hint);
                print("API name[{}]: {:s}\n", count, APIname);
                count++;
            }
            ++cnt;
        }
    }
    else return;
}

int main()
{
    
    PEFile pe(L"C:\\Users\\wjzns\\Desktop\\test2.exe");
    if (!pe.IsValid())
    {
        PrintLastError(pe.getLastErrorApi().data(), pe.getLastErrorCode());
        return 0;
    }
    printPEinfo(pe);
    return 0;
}
```
pe.cpp
```cpp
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
```
pe.h
```cpp
    BOOL Is64Bit() const
	{
		if (magic_ == IMAGE_NT_OPTIONAL_HDR64_MAGIC)
		{
			return TRUE;
		}
		else if (magic_ == IMAGE_NT_OPTIONAL_HDR32_MAGIC)
		{
			return FALSE;
		}
		else
		{
			return -1;
		}
	}
    const IMAGE_NT_HEADERS64* NtHeaders64() const {return ntHeaders64_;}
	const IMAGE_NT_HEADERS32* NtHeaders32() const { return ntHeaders32_; }

    const IMAGE_OPTIONAL_HEADER64* OptionalHeader64() const { return optionalHeader64_; }
	const IMAGE_OPTIONAL_HEADER32* OptionalHeader32() const { return optionalHeader32_; }

    const IMAGE_NT_HEADERS64* ntHeaders64_ = nullptr;
	const IMAGE_NT_HEADERS32* ntHeaders32_ = nullptr;

    const IMAGE_OPTIONAL_HEADER64* optionalHeader64_ = nullptr;
	const IMAGE_OPTIONAL_HEADER32* optionalHeader32_ = nullptr;
```
一部分是增加了对32位和64位程序的区分，另一部分是导入表的主要代码\
以下是对导入表的解析结果，序号部分暂时不做解析（以后再说）。\
使用的样本是米哈游启动器和比特彗星的32位版本，由于比特彗星的导入表项目比较多，故不作展示
```c
DLL name[0]: KERNEL32.dll
Original first thunk:
Addr: 0x000000000052de6c | Hint: 0x375 | API name[0]: HeapSize
Addr: 0x000000000052de78 | Hint: 0x2d4 | API name[1]: GetProcessHeap
Addr: 0x000000000052de8a | Hint: 0x387 | API name[2]: InitializeCriticalSectionEx
Addr: 0x000000000052dea8 | Hint: 0x123 | API name[3]: DeleteCriticalSection
Addr: 0x000000000052dec0 | Hint: 0x232 | API name[4]: GetCurrentProcess
Addr: 0x000000000052ded4 | Hint: 0x233 | API name[5]: GetCurrentProcessId
Addr: 0x000000000052deea | Hint: 0x237 | API name[6]: GetCurrentThreadId
Addr: 0x000000000052df00 | Hint: 0x0f6 | API name[7]: CreateProcessW
Addr: 0x000000000052df12 | Hint: 0x27e | API name[8]: GetLocalTime
Addr: 0x000000000052df22 | Hint: 0x1af | API name[9]: FindResourceExW
Addr: 0x000000000052df34 | Hint: 0x291 | API name[10]: GetModuleFileNameW
Addr: 0x000000000052df4a | Hint: 0x3ea | API name[11]: LoadResource
Addr: 0x000000000052df5a | Hint: 0x3fe | API name[12]: LockResource
Addr: 0x000000000052df6a | Hint: 0x5b3 | API name[13]: SizeofResource
Addr: 0x000000000052df7c | Hint: 0x1b0 | API name[14]: FindResourceW
Addr: 0x000000000052df8c | Hint: 0x3f2 | API name[15]: LocalFree
Addr: 0x000000000052df98 | Hint: 0x1c1 | API name[16]: FormatMessageW
Addr: 0x000000000052dfaa | Hint: 0x412 | API name[17]: MultiByteToWideChar
Addr: 0x000000000052dfc0 | Hint: 0x4ce | API name[18]: RegisterWaitForSingleObject
Addr: 0x000000000052dfde | Hint: 0x1f1 | API name[19]: GetCommandLineW
Addr: 0x000000000052dff0 | Hint: 0x1c5 | API name[20]: FreeLibrary
Addr: 0x000000000052dffe | Hint: 0x2cd | API name[21]: GetProcAddress
Addr: 0x000000000052e010 | Hint: 0x3e7 | API name[22]: LoadLibraryW
Addr: 0x000000000052e020 | Hint: 0x2f3 | API name[23]: GetStdHandle
Addr: 0x000000000052e030 | Hint: 0x64b | API name[24]: WriteFile
Addr: 0x000000000052e03c | Hint: 0x5b4 | API name[25]: Sleep
Addr: 0x000000000052e044 | Hint: 0x24e | API name[26]: GetDynamicTimeZoneInformation
Addr: 0x000000000052e064 | Hint: 0x637 | API name[27]: WideCharToMultiByte
Addr: 0x000000000052e07a | Hint: 0x216 | API name[28]: GetConsoleMode
Addr: 0x000000000052e08c | Hint: 0x640 | API name[29]: WriteConsoleA
Addr: 0x000000000052e09c | Hint: 0x21c | API name[30]: GetConsoleScreenBufferInfo
Addr: 0x000000000052e0ba | Hint: 0x534 | API name[31]: SetConsoleTextAttribute
Addr: 0x000000000052e0d4 | Hint: 0x295 | API name[32]: GetModuleHandleW
Addr: 0x000000000052e0e8 | Hint: 0x319 | API name[33]: GetTempPathW
Addr: 0x000000000052e0f8 | Hint: 0x128 | API name[34]: DeleteFileW
Addr: 0x000000000052e106 | Hint: 0x261 | API name[35]: GetFileAttributesW
Addr: 0x000000000052e11c | Hint: 0x498 | API name[36]: ReadFile
Addr: 0x000000000052e128 | Hint: 0x40b | API name[37]: MoveFileExW
Addr: 0x000000000052e136 | Hint: 0x0d7 | API name[38]: CreateFileMappingW
Addr: 0x000000000052e14c | Hint: 0x401 | API name[39]: MapViewOfFile
Addr: 0x000000000052e15c | Hint: 0x5e9 | API name[40]: UnmapViewOfFile
Addr: 0x000000000052e16e | Hint: 0x548 | API name[41]: SetEvent
Addr: 0x000000000052e17a | Hint: 0x4ec | API name[42]: ResetEvent
Addr: 0x000000000052de60 | Hint: 0x370 | API name[43]: HeapFree
Addr: 0x000000000052e198 | Hint: 0x610 | API name[44]: WaitForSingleObject
Addr: 0x000000000052e1ae | Hint: 0x0ea | API name[45]: CreateMutexW
Addr: 0x000000000052e1be | Hint: 0x0ce | API name[46]: CreateEventW
Addr: 0x000000000052e1ce | Hint: 0x422 | API name[47]: OpenEventW
Addr: 0x000000000052e1dc | Hint: 0x5fa | API name[48]: VerSetConditionMask
Addr: 0x000000000052e1f2 | Hint: 0x244 | API name[49]: GetDiskFreeSpaceExW
Addr: 0x000000000052e208 | Hint: 0x361 | API name[50]: GlobalMemoryStatusEx
Addr: 0x000000000052e220 | Hint: 0x5fe | API name[51]: VerifyVersionInfoW
Addr: 0x000000000052e236 | Hint: 0x292 | API name[52]: GetModuleHandleA
Addr: 0x000000000052e24a | Hint: 0x133 | API name[53]: DeviceIoControl
Addr: 0x000000000052e25c | Hint: 0x470 | API name[54]: QueryPerformanceCounter
Addr: 0x000000000052e276 | Hint: 0x304 | API name[55]: GetSystemInfo
Addr: 0x000000000052e286 | Hint: 0x5ff | API name[56]: VirtualAlloc
Addr: 0x000000000052e296 | Hint: 0x605 | API name[57]: VirtualProtect
Addr: 0x000000000052e2a8 | Hint: 0x602 | API name[58]: VirtualFree
Addr: 0x000000000052e2b6 | Hint: 0x2e0 | API name[59]: GetProcessWorkingSetSize
Addr: 0x000000000052e2d2 | Hint: 0x604 | API name[60]: VirtualLock
Addr: 0x000000000052e2e0 | Hint: 0x609 | API name[61]: VirtualUnlock
Addr: 0x000000000052e2f0 | Hint: 0x52b | API name[62]: SetConsoleMode
Addr: 0x000000000052e302 | Hint: 0x3e4 | API name[63]: LoadLibraryA
Addr: 0x000000000052e312 | Hint: 0x32c | API name[64]: GetTickCount
Addr: 0x000000000052ef5c | Hint: 0x64a | API name[65]: WriteConsoleW
Addr: 0x000000000052ef4c | Hint: 0x542 | API name[66]: SetEndOfFile
Addr: 0x000000000052ef32 | Hint: 0x1c4 | API name[67]: FreeEnvironmentStringsW
Addr: 0x000000000052ef18 | Hint: 0x253 | API name[68]: GetEnvironmentStringsW
Addr: 0x000000000052ef06 | Hint: 0x1f0 | API name[69]: GetCommandLineA
Addr: 0x000000000052eefa | Hint: 0x2b6 | API name[70]: GetOEMCP
Addr: 0x000000000052eef0 | Hint: 0x1cc | API name[71]: GetACP
Addr: 0x000000000052eede | Hint: 0x3ae | API name[72]: IsValidCodePage
Addr: 0x000000000052eec6 | Hint: 0x51b | API name[73]: SetConsoleCtrlHandler
Addr: 0x000000000052eeb6 | Hint: 0x495 | API name[74]: ReadConsoleW
Addr: 0x000000000052ee9c | Hint: 0x333 | API name[75]: GetTimeZoneInformation
Addr: 0x000000000052ee8c | Hint: 0x57f | API name[76]: SetStdHandle
Addr: 0x000000000052ee78 | Hint: 0x555 | API name[77]: SetFilePointerEx
Addr: 0x000000000052ee68 | Hint: 0x268 | API name[78]: GetFileSizeEx
Addr: 0x000000000052ee52 | Hint: 0x21a | API name[79]: GetConsoleOutputCP
Addr: 0x000000000052ee3e | Hint: 0x1b9 | API name[80]: FlushFileBuffers
Addr: 0x000000000052ee28 | Hint: 0x16d | API name[81]: EnumSystemLocalesW
Addr: 0x000000000052ee12 | Hint: 0x339 | API name[82]: GetUserDefaultLCID
Addr: 0x000000000052ee02 | Hint: 0x3b0 | API name[83]: IsValidLocale
Addr: 0x000000000052edf0 | Hint: 0x281 | API name[84]: GetLocaleInfoW
Addr: 0x000000000052ede0 | Hint: 0x3d4 | API name[85]: LCMapStringW
Addr: 0x000000000052edce | Hint: 0x0aa | API name[86]: CompareStringW
Addr: 0x000000000052edbc | Hint: 0x331 | API name[87]: GetTimeFormatW
Addr: 0x000000000052de52 | Hint: 0x373 | API name[88]: HeapReAlloc
Addr: 0x000000000052de46 | Hint: 0x36c | API name[89]: HeapAlloc
Addr: 0x000000000052de38 | Hint: 0x36f | API name[90]: HeapDestroy
Addr: 0x000000000052de28 | Hint: 0x27d | API name[91]: GetLastError
Addr: 0x000000000052de0a | Hint: 0x5a4 | API name[92]: SetUnhandledExceptionFilter
Addr: 0x000000000052ddfc | Hint: 0x094 | API name[93]: CloseHandle
Addr: 0x000000000052ddec | Hint: 0x11c | API name[94]: DecodePointer
Addr: 0x000000000052ddde | Hint: 0x0da | API name[95]: CreateFileW
Addr: 0x000000000052ddca | Hint: 0x0c9 | API name[96]: CreateDirectoryW
Addr: 0x000000000052e188 | Hint: 0x4d5 | API name[97]: ReleaseMutex
Addr: 0x000000000052ddb0 | Hint: 0x546 | API name[98]: SetEnvironmentVariableW
Addr: 0x000000000052edaa | Hint: 0x23d | API name[99]: GetDateFormatW
Addr: 0x000000000052eda0 | Hint: 0x1b5 | API name[100]: FlsFree
Addr: 0x000000000052ed92 | Hint: 0x1b7 | API name[101]: FlsSetValue
Addr: 0x000000000052ed84 | Hint: 0x1b6 | API name[102]: FlsGetValue
Addr: 0x000000000052ed78 | Hint: 0x1b4 | API name[103]: FlsAlloc
Addr: 0x000000000052ed64 | Hint: 0x236 | API name[104]: GetCurrentThread
Addr: 0x000000000052ed56 | Hint: 0x178 | API name[105]: ExitProcess
Addr: 0x000000000052ed40 | Hint: 0x294 | API name[106]: GetModuleHandleExW
Addr: 0x000000000052ed24 | Hint: 0x1c6 | API name[107]: FreeLibraryAndExitThread
Addr: 0x000000000052ed14 | Hint: 0x4f3 | API name[108]: ResumeThread
Addr: 0x000000000052e5c6 | Hint: 0x1c0 | API name[109]: FormatMessageA
Addr: 0x000000000052e5d8 | Hint: 0x280 | API name[110]: GetLocaleInfoEx
Addr: 0x000000000052e5ea | Hint: 0x53b | API name[111]: SetCurrentDirectoryW
Addr: 0x000000000052e602 | Hint: 0x22b | API name[112]: GetCurrentDirectoryW
Addr: 0x000000000052e61a | Hint: 0x18f | API name[113]: FindClose
Addr: 0x000000000052e626 | Hint: 0x19a | API name[114]: FindFirstFileW
Addr: 0x000000000052e638 | Hint: 0x195 | API name[115]: FindFirstFileExW
Addr: 0x000000000052e64c | Hint: 0x1a6 | API name[116]: FindNextFileW
Addr: 0x000000000052e65c | Hint: 0x25e | API name[117]: GetFileAttributesExW
Addr: 0x000000000052e674 | Hint: 0x263 | API name[118]: GetFileInformationByHandle
Addr: 0x000000000052e692 | Hint: 0x26c | API name[119]: GetFinalPathNameByHandleW
Addr: 0x000000000052e6ae | Hint: 0x275 | API name[120]: GetFullPathNameW
Addr: 0x000000000052e6c2 | Hint: 0x54f | API name[121]: SetFileAttributesW
Addr: 0x000000000052e6d8 | Hint: 0x552 | API name[122]: SetFileInformationByHandle
Addr: 0x000000000052e6f6 | Hint: 0x558 | API name[123]: SetFileTime
Addr: 0x000000000052e704 | Hint: 0x024 | API name[124]: AreFileApisANSI
Addr: 0x000000000052e716 | Hint: 0x0c6 | API name[125]: CreateDirectoryExW
Addr: 0x000000000052e72c | Hint: 0x0bc | API name[126]: CopyFileW
Addr: 0x000000000052e738 | Hint: 0x0de | API name[127]: CreateHardLinkW
Addr: 0x000000000052e74a | Hint: 0x264 | API name[128]: GetFileInformationByHandleEx
Addr: 0x000000000052e76a | Hint: 0x101 | API name[129]: CreateSymbolicLinkW
Addr: 0x000000000052e780 | Hint: 0x471 | API name[130]: QueryPerformanceFrequency
Addr: 0x000000000052e79c | Hint: 0x4d8 | API name[131]: ReleaseSRWLockExclusive
Addr: 0x000000000052e7b6 | Hint: 0x000 | API name[132]: AcquireSRWLockExclusive
Addr: 0x000000000052e7d0 | Hint: 0x5dd | API name[133]: TryAcquireSRWLockExclusive
Addr: 0x000000000052e7ee | Hint: 0x4d9 | API name[134]: ReleaseSRWLockShared
Addr: 0x000000000052e806 | Hint: 0x001 | API name[135]: AcquireSRWLockShared
Addr: 0x000000000052e81e | Hint: 0x5de | API name[136]: TryAcquireSRWLockShared
Addr: 0x000000000052e838 | Hint: 0x4ff | API name[137]: RtlPcToFileHeader
Addr: 0x000000000052e84c | Hint: 0x487 | API name[138]: RaiseException
Addr: 0x000000000052e85e | Hint: 0x611 | API name[139]: WaitForSingleObjectEx
Addr: 0x000000000052e876 | Hint: 0x5bf | API name[140]: SwitchToThread
Addr: 0x000000000052e888 | Hint: 0x259 | API name[141]: GetExitCodeThread
Addr: 0x000000000052e89c | Hint: 0x2a2 | API name[142]: GetNativeSystemInfo
Addr: 0x000000000052e8b2 | Hint: 0x619 | API name[143]: WakeConditionVariable
Addr: 0x000000000052e8ca | Hint: 0x618 | API name[144]: WakeAllConditionVariable
Addr: 0x000000000052e8e6 | Hint: 0x5b6 | API name[145]: SleepConditionVariableSRW
Addr: 0x000000000052e902 | Hint: 0x149 | API name[146]: EnterCriticalSection
Addr: 0x000000000052e91a | Hint: 0x3e0 | API name[147]: LeaveCriticalSection
Addr: 0x000000000052e932 | Hint: 0x145 | API name[148]: EncodePointer
Addr: 0x000000000052e942 | Hint: 0x3d3 | API name[149]: LCMapStringEx
Addr: 0x000000000052e952 | Hint: 0x380 | API name[150]: InitOnceExecuteOnce
Addr: 0x000000000052e968 | Hint: 0x0cd | API name[151]: CreateEventExW
Addr: 0x000000000052e97a | Hint: 0x0fc | API name[152]: CreateSemaphoreExW
Addr: 0x000000000052e990 | Hint: 0x1bb | API name[153]: FlushProcessWriteBuffers
Addr: 0x000000000052e9ac | Hint: 0x234 | API name[154]: GetCurrentProcessorNumber
Addr: 0x000000000052e9c8 | Hint: 0x30a | API name[155]: GetSystemTimeAsFileTime
Addr: 0x000000000052e9e2 | Hint: 0x32d | API name[156]: GetTickCount64
Addr: 0x000000000052e9f4 | Hint: 0x1c7 | API name[157]: FreeLibraryWhenCallbackReturns
Addr: 0x000000000052ea16 | Hint: 0x107 | API name[158]: CreateThreadpoolTimer
Addr: 0x000000000052ea2e | Hint: 0x59d | API name[159]: SetThreadpoolTimer
Addr: 0x000000000052ea44 | Hint: 0x613 | API name[160]: WaitForThreadpoolTimerCallbacks
Addr: 0x000000000052ea66 | Hint: 0x09f | API name[161]: CloseThreadpoolTimer
Addr: 0x000000000052ea7e | Hint: 0x108 | API name[162]: CreateThreadpoolWait
Addr: 0x000000000052ea96 | Hint: 0x59f | API name[163]: SetThreadpoolWait
Addr: 0x000000000052eaaa | Hint: 0x0a0 | API name[164]: CloseThreadpoolWait
Addr: 0x000000000052eac0 | Hint: 0x2f8 | API name[165]: GetStringTypeW
Addr: 0x000000000052ead2 | Hint: 0x0a8 | API name[166]: CompareStringEx
Addr: 0x000000000052eae4 | Hint: 0x1db | API name[167]: GetCPInfo
Addr: 0x000000000052eaf0 | Hint: 0x4f5 | API name[168]: RtlCaptureContext
Addr: 0x000000000052eb04 | Hint: 0x4fd | API name[169]: RtlLookupFunctionEntry
Addr: 0x000000000052eb1e | Hint: 0x504 | API name[170]: RtlVirtualUnwind
Addr: 0x000000000052eb32 | Hint: 0x5e6 | API name[171]: UnhandledExceptionFilter
Addr: 0x000000000052eb4e | Hint: 0x5c4 | API name[172]: TerminateProcess
Addr: 0x000000000052eb62 | Hint: 0x3a8 | API name[173]: IsProcessorFeaturePresent
Addr: 0x000000000052eb7e | Hint: 0x3a0 | API name[174]: IsDebuggerPresent
Addr: 0x000000000052eb92 | Hint: 0x2f1 | API name[175]: GetStartupInfoW
Addr: 0x000000000052eba4 | Hint: 0x38a | API name[176]: InitializeSListHead
Addr: 0x000000000052ebba | Hint: 0x43a | API name[177]: OutputDebugStringW
Addr: 0x000000000052ebd0 | Hint: 0x503 | API name[178]: RtlUnwindEx
Addr: 0x000000000052ebde | Hint: 0x390 | API name[179]: InterlockedPushEntrySList
Addr: 0x000000000052ebfa | Hint: 0x38e | API name[180]: InterlockedFlushSList
Addr: 0x000000000052ec12 | Hint: 0x564 | API name[181]: SetLastError
Addr: 0x000000000052ec22 | Hint: 0x386 | API name[182]: InitializeCriticalSectionAndSpinCount
Addr: 0x000000000052ec4a | Hint: 0x5d6 | API name[183]: TlsAlloc
Addr: 0x000000000052ec56 | Hint: 0x5d8 | API name[184]: TlsGetValue
Addr: 0x000000000052ec64 | Hint: 0x5d9 | API name[185]: TlsSetValue
Addr: 0x000000000052ec72 | Hint: 0x5d7 | API name[186]: TlsFree
Addr: 0x000000000052ec7c | Hint: 0x3e6 | API name[187]: LoadLibraryExW
Addr: 0x000000000052ec8e | Hint: 0x24b | API name[188]: GetDriveTypeW
Addr: 0x000000000052ec9e | Hint: 0x26a | API name[189]: GetFileType
Addr: 0x000000000052ecac | Hint: 0x443 | API name[190]: PeekNamedPipe
Addr: 0x000000000052ecbc | Hint: 0x5c1 | API name[191]: SystemTimeToTzSpecificLocalTime
Addr: 0x000000000052ecde | Hint: 0x184 | API name[192]: FileTimeToSystemTime
Addr: 0x000000000052ecf6 | Hint: 0x103 | API name[193]: CreateThread
Addr: 0x000000000052ed06 | Hint: 0x179 | API name[194]: ExitThread
Addr: 0x000000000052ef6c | Hint: 0x502 | API name[195]: RtlUnwind
DLL name[1]: USER32.dll
Original first thunk:
Addr: 0x000000000052e374 | Hint: 0x165 | API name[0]: GetInputState
Addr: 0x000000000052e330 | Hint: 0x3c5 | API name[1]: UnregisterClassW
Addr: 0x000000000052e362 | Hint: 0x18a | API name[2]: GetMessageTime
Addr: 0x000000000052e352 | Hint: 0x189 | API name[3]: GetMessagePos
Addr: 0x000000000052e344 | Hint: 0x28b | API name[4]: MessageBoxW
Addr: 0x000000000052e384 | Hint: 0x142 | API name[5]: GetCursorPos
Addr: 0x000000000052e394 | Hint: 0x127 | API name[6]: GetCaretPos
DLL name[2]: SHELL32.dll
Original first thunk:
Addr: 0x000000000052e3c0 | Hint: 0x009 | API name[0]: CommandLineToArgvW
Addr: 0x000000000052e3d6 | Hint: 0x16e | API name[1]: SHGetSpecialFolderPathW
Addr: 0x000000000052e3ae | Hint: 0x1af | API name[2]: ShellExecuteExW
DLL name[3]: ole32.dll
Original first thunk:
Addr: 0x000000000052e3fc | Hint: 0x091 | API name[0]: CoUninitialize
Addr: 0x000000000052e432 | Hint: 0x02b | API name[1]: CoCreateInstance
Addr: 0x000000000052e41e | Hint: 0x087 | API name[2]: CoSetProxyBlanket
Addr: 0x000000000052e40e | Hint: 0x060 | API name[3]: CoInitialize
DLL name[4]: OLEAUT32.dll
Original first thunk:
Order: 0x00000000000000c8
Order: 0x000000000000000c
Order: 0x00000000000000ca
Order: 0x00000000000000c9
Order: 0x0000000000000006
Order: 0x0000000000000002
Order: 0x0000000000000008
Order: 0x0000000000000009
DLL name[5]: ADVAPI32.dll
Original first thunk:
Addr: 0x000000000052e4f6 | Hint: 0x29f | API name[0]: RegSetValueExW
Addr: 0x000000000052e4e2 | Hint: 0x28f | API name[1]: RegQueryValueExW
Addr: 0x000000000052e4ce | Hint: 0x289 | API name[2]: RegQueryInfoKeyW
Addr: 0x000000000052e4be | Hint: 0x282 | API name[3]: RegOpenKeyExW
Addr: 0x000000000052e4b0 | Hint: 0x274 | API name[4]: RegFlushKey
Addr: 0x000000000052e4a0 | Hint: 0x270 | API name[5]: RegEnumKeyExW
Addr: 0x000000000052e48e | Hint: 0x269 | API name[6]: RegDeleteValueW
Addr: 0x000000000052e47e | Hint: 0x265 | API name[7]: RegDeleteKeyW
Addr: 0x000000000052e46c | Hint: 0x25a | API name[8]: RegCreateKeyExW
Addr: 0x000000000052e45e | Hint: 0x251 | API name[9]: RegCloseKey
DLL name[6]: SHLWAPI.dll
Original first thunk:
Addr: 0x000000000052e524 | Hint: 0x049 | API name[0]: PathFileExistsW
Addr: 0x000000000052e536 | Hint: 0x08f | API name[1]: PathRemoveFileSpecW
Addr: 0x000000000052e516 | Hint: 0x037 | API name[2]: PathAppendW
DLL name[7]: dbghelp.dll
Original first thunk:
Addr: 0x000000000052e558 | Hint: 0x01d | API name[0]: MiniDumpWriteDump
DLL name[8]: VERSION.dll
Original first thunk:
Addr: 0x000000000052e5a8 | Hint: 0x010 | API name[0]: VerQueryValueW
Addr: 0x000000000052e592 | Hint: 0x008 | API name[1]: GetFileVersionInfoW
Addr: 0x000000000052e578 | Hint: 0x007 | API name[2]: GetFileVersionInfoSizeW
```
Origional first thunk 和 First thunk在文件里看着是一样的，都是对应API名的rva组成的表\
但加载到内存中时，两者并不一样，Original fitst thunk指向的INT仍然是文件中的偏移，而First thunk指向的IAT，是内存中的地址，这些地址定位到对应的API。\
可以推断出来程序被加载到内存中时，IAT中的内容被替换为内存中实际地址，且对应API与INT指向的API名称一致\

### 如何观测到内存中两个表：\
首先借助十六进制工具得到Original first thunk偏移
![Img 639326159076647511](images/img_639326159076647511.png)
xdbg中按ctrl+shift+G转到该地址
![Img 639326159596755042](images/img_639326159596755042.png)
减去0x1000转到INT表如下
![Img 639326160345608443](images/img_639326160345608443.png)
同理，通过工具得到First thunk偏移，并定位到该字段
![Img 639326161627329486](images/img_639326161627329486.png)
同样减去0x1000定位到IAT表，如下（这下终于明白啥是IAT了）
![Img 639326162434671262](images/img_639326162434671262.png)
然后再在反汇编中转到第一个地址，找到了这个API RtlSizeHeap
![Img 639326169874073604](images/img_639326169874073604.png)
与实际上从INT定位到的API一致

关于RtlSizeHeap和HeapSize名称不同的原因，ai是这样解释的：
![Img 639326173211671865](images/img_639326173211671865.png)