#include <print>
#include "pe.h"
#include "error.h"
void printPEinfo(const PEFile& pe)
{
    const IMAGE_FILE_HEADER& fh = pe.FileHeaders();
    const IMAGE_SECTION_HEADER* sh = pe.SectionHeader();
    
    //1定位nt头，已在pe.h/pe.cpp内部实现
    //2确认签名，找可选头，上边已经列出来了
    //3拿到节表结构体
    using std::print;
    
    for (int i = 0; i < fh.NumberOfSections; i++)
    {   
        const DWORD characteristics = sh[i].Characteristics;
        const bool readable = (characteristics & IMAGE_SCN_MEM_READ) != 0;
        const bool writable = (characteristics & IMAGE_SCN_MEM_WRITE) != 0;
        const bool executable = (characteristics & IMAGE_SCN_MEM_EXECUTE) != 0;

        print("Section[{}]:\n", i);
        print("        |-Name: {:.8s}\n",(char*)sh[i].Name);
        //RVA ? FOA
        print("        |-Virtual Address (RVA): {:#x}\n", sh[i].VirtualAddress);
        print("        |-Virtual Size: {:#x}\n",sh[i].Misc.VirtualSize);
        print("        |-Size of Raw Data: {:#x}\n",sh[i].SizeOfRawData);
        print("        |-Pointer to Raw Data: {:#x}\n",sh[i].PointerToRawData);
        print("        |-Characteristics: {} {} {}\n",
            readable ? 'R' : 'r',
            writable ? 'W' : 'w',
            executable ? 'X' : 'x');
        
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