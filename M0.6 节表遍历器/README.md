# 项目介绍
| 编号 | 小项目 | 要练的点 | 验收标准（客观判据） | 产出物 |
|---|---|---|---|---|
| 0.6 | **节表遍历器** | `IMAGE_SECTION_HEADER` 数组 | 以表格输出每个节的 `Name` / `VirtualAddress` / `VirtualSize` / `SizeOfRawData` / `PointerToRawData` / `Characteristics`（含 `IMAGE_SCN_MEM_EXECUTE` 等标志）；**能指出哪两个值不相等以及为什么**（文件对齐 0x200 vs 内存对齐 0x1000） | 同 0.5 |

# 源码
pe.h 新增section header查询API
```cpp
const IMAGE_SECTION_HEADER* SectionHeader() const { return sectionHeader_; }
const IMAGE_SECTION_HEADER* sectionHeader_ = nullptr;
```
pe.cpp 新增sectionheader解析
```cpp
sectionHeader_ = reinterpret_cast<const IMAGE_SECTION_HEADER*>(
		reinterpret_cast<const BYTE*>(&ntHeaders_->OptionalHeader)
		+ ntHeaders_->FileHeader.SizeOfOptionalHeader
		);
```
main.cpp ps:这个exe是把米哈游启动器放到桌面上了
```cpp
#include <print>
#include "pe.h"
#include "error.h"
void printPEinfo(const PEFile& pe)
{
    const IMAGE_FILE_HEADER& fh = pe.FileHeaders();
    const IMAGE_SECTION_HEADER* sh = pe.SectionHeader();
    
    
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
        print("        |-Size of Raw Data: {}\n",sh[i].SizeOfRawData);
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
```
程序输出:
```
Section[0]:
        |-Name: .text
        |-Virtual Address (RVA): 0x1000
        |-Virtual Size: 0x428b6e
        |-Size of Raw Data: 4361216
        |-Pointer to Raw Data: 0x400
        |-Characteristics: R w X
Section[1]:
        |-Name: .rdata
        |-Virtual Address (RVA): 0x42a000
        |-Virtual Size: 0x104f78
        |-Size of Raw Data: 1069056
        |-Pointer to Raw Data: 0x429000
        |-Characteristics: R w x
Section[2]:
        |-Name: .data
        |-Virtual Address (RVA): 0x52f000
        |-Virtual Size: 0x1aa7c
        |-Size of Raw Data: 61952
        |-Pointer to Raw Data: 0x52e000
        |-Characteristics: R W x
Section[3]:
        |-Name: .pdata
        |-Virtual Address (RVA): 0x54a000
        |-Virtual Size: 0x30ef4
        |-Size of Raw Data: 200704
        |-Pointer to Raw Data: 0x53d200
        |-Characteristics: R w x
Section[4]:
        |-Name: memcpy_
        |-Virtual Address (RVA): 0x57b000
        |-Virtual Size: 0x108
        |-Size of Raw Data: 512
        |-Pointer to Raw Data: 0x56e200
        |-Characteristics: R W x
Section[5]:
        |-Name: _RDATA
        |-Virtual Address (RVA): 0x57c000
        |-Virtual Size: 0x1f4
        |-Size of Raw Data: 512
        |-Pointer to Raw Data: 0x56e400
        |-Characteristics: R w x
Section[6]:
        |-Name: .rsrc
        |-Virtual Address (RVA): 0x57d000
        |-Virtual Size: 0x6ccf8
        |-Size of Raw Data: 445952
        |-Pointer to Raw Data: 0x56e600
        |-Characteristics: R w x
Section[7]:
        |-Name: .reloc
        |-Virtual Address (RVA): 0x5ea000
        |-Virtual Size: 0x3f0c
        |-Size of Raw Data: 16384
        |-Pointer to Raw Data: 0x5db400
        |-Characteristics: R w x
```
直接读取结构体就可以把各部分内容获取出来
需要注意的就是需要限制Name长度为8字节，如果不给限制的话，就像下面这样
![Img 639323646601946280](images/img_639323646601946280.png)
读了九个字节，已经到Misc了。\
另外，输出结果显示其中有两对数据还是不太一样的。\
一对是Virtual Address和Pointer to Raw Data；\
另一对是Virtual Size和Size of Raw Data。
这是因为带Virtual的是与内存有关的数值，依照SectionAlignment对齐，带Raw Data的与磁盘中文件的存储有关，按照FileAlignment对齐。\
通常情况下SectionAlignment默认0x1000，FileAlignment默认0x200，所以两者会有差异。\
后面考虑加入RVA和FOA转换的API