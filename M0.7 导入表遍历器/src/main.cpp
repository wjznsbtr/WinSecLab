#include <print>
#include "pe.h"
#include "error.h"
void printPEinfo(const PEFile& pe)
{
    const IMAGE_FILE_HEADER* fh = pe.FileHeaders();
    const IMAGE_OPTIONAL_HEADER* oh = pe.OptionalHeader64();
    const IMAGE_SECTION_HEADER* sh = pe.SectionHeader();
    

    //1定位nt头，已在pe.h/pe.cpp内部实现
    //2确认签名，找可选头，上边已经列出来了
    //3拿到节表结构体
    using std::print;
    //导入目录入口
    const IMAGE_DATA_DIRECTORY& ImpDir = oh->DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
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
        print("DLL name[{}]: {}\n", cnt,dllName);

        //得到OriginalFirstThunk
        const DWORD* OFT = reinterpret_cast<const DWORD*>(pe.FoaToPtr(OFTFOA));
        print("Original First Thunk: {:#018x}\n", *(QWORD*)OFT);
        ++cnt;
    }
    
}

int main()
{
    
    PEFile pe(L"C:\\Users\\wjzns\\Desktop\\test.exe");
    if (!pe.IsValid())
    {
        PrintLastError(pe.getLastErrorApi().data(), pe.getLastErrorCode());
        return 0;
    }
    printPEinfo(pe);
    return 0;
}