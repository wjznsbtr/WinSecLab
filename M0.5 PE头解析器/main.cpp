#include "pe.h"
#include "error.h"
#include <print>
void printPEinfo(const PEFile& pe)
{
    const IMAGE_FILE_HEADER& fh = pe.FileHeaders();
    const IMAGE_OPTIONAL_HEADER oh = pe.OptionalHeader();

    std::print("Machine: {:#06x}\n", fh.Machine);
    std::print("Number of Sections: {}\n", fh.NumberOfSections);
    std::print("Address of Entry Point: {:#010x}\n", oh.AddressOfEntryPoint);
    std::print("Image Base: {:#018x}\n", oh.ImageBase);
    std::print("Size of Image: {}\n", oh.SizeOfImage);
    std::print("Sub System: {}\n",oh.Subsystem);
}

int main()
{
	PEFile pe(L"D:\\Game\\HoYoPlay\\launcher.exe");
    if (!pe.IsValid())
    {
        PrintLastError(pe.getLastErrorApi().data());
        return 0;
    }
	printPEinfo(pe);
	return 0;
}