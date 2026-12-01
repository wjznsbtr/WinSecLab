# Windows 用户态攻防工程 · 学习路线（修订版）

> 环境基线：Visual Studio（C++ / 空项目 / x64 与 Win32 双配置）+ Win10 x64 快照虚拟机
> 定位：**不是「学 Windows API」的教程，而是「Windows 用户态攻防工程」的实操清单**
> 版本：v2（在 v1 清单基础上整改，整改点见文末「附录 G」）

---

## 0. 先读这一节，否则你会用力用错地方

### 0.1 v1 清单混了三条线，必须先拆开

| 线 | 对应项目 | 性质 | 处理策略 |
|---|---|---|---|
| **A. 通用 Win32 系统编程** | 0-A、1.1–1.3、2.1、2.5、3.3、4.2–4.5、8.1、9.x | 任何 Windows 开发都要会，与安全无关 | 只做到「够用」，不追求完美 |
| **B. 攻防对抗（造 + 检测）** | 1.4–1.6、2.3、2.4、5.x、6.x、7.x、10.1–10.3 | **本清单真正的价值所在** | 全部必做，且必须产出检测物 |
| **C. 漏洞利用前置** | 2.6、5.4、5.5、10.5 | 通往 exploit 开发的门口 | 按兴趣选做，做则做透 |

**结论：B 线不可省，A 线可压缩，C 线看目标。** v1 没有做这个区分，照单全做会把大量精力花在通用技能上。

### 0.2 三处难度断崖，提前知道

| 位置 | 断崖原因 | 应对预案（已写入对应小节） |
|---|---|---|
| **5.4 / 5.5**（第一、第二高） | PE 手动映射：节区对齐、重定位表、IAT 修复、x64 异常表。算错一步 = 目标进程静默崩溃，无任何提示 | 5.5 允许降级实现（先只支持「无重定位 + 无 TLS + 无异常表」的简单 DLL），跑通后再补 |
| **6.2 + 6.3 组合** | trampoline 必须按**完整指令长度**覆盖，否则跳回去执行半条指令；6.3 又牵扯 `SizeOfRawData` 与 `VirtualSize` 的对齐差异 | 允许引入长度反汇编（Capstone 或手写长度表），这是本项唯一推荐用第三方库的地方 |
| **7.2 / 7.3** | 10 种手法里有 3–4 种文档残缺（`ProcessDebugObjectHandle`、`HideFromDebugger`、硬件断点检测），需查 Vergilius / ReactOS 源码 | 每项先写「检测」，立刻写「绕过」，不要攒到最后 |

### 0.3 硬前置能力自检（缺了会直接卡死，不是「以后补」能解决的）

打勾之前不建议开工模块 4 之后的内容：

- [ ] **C/C++ 内存级能力**：能说清结构体布局与对齐、结构体指针运算、函数指针、`__stdcall`/`__fastcall`/x64 统一调用约定、`extern "C"` 的作用、编译与链接产物（`.obj`/`.lib`/`.dll`/`.exe`）的区别
- [ ] **能读 x86/x64 汇编**：函数序言 `push rbp; mov rbp, rsp`、常见指令、栈帧、通用寄存器与 `rsp` 对齐规则
- [ ] **会用调试器而不是只会下断点**：x64dbg 里看寄存器 / 栈 / 内存、单步跟进、直接改内存、在反汇编视图里认函数边界
- [ ] **OS 概念**：虚拟内存与分页、进程 / 线程 / 句柄表、令牌与完整性级别、PE 文件格式
- [ ] **英文文档阅读**：MSDN / Vergilius Project / ReactOS 源码 / ntinernals 全英文

### 0.4 三条贯穿全程的纪律

1. **每个攻击项目必须产出检测物**：完成 1.5 就写 `detect/remote-thread.yar`，完成 3.4 就写 `detect/persistence-run-key.yml`。**没有检测产出的项目视为未完成。**
2. **所有注入 / 内存操作只打「自己的靶进程」或本机 notepad**，绝不对系统关键进程操作。靶进程规范见附录 B。
3. **VM 快照是纪律不是建议**：5.4 写错 PE、2.6 堆喷射、8.x 动令牌都可能把目标或会话搞挂，每完成一个项目做一次快照。

---

## 模块 0：地基（0-A 系统 API / 0-B PE 结构）

> v1 把 PE 塞在表格下方一句话里，但它实际是 5.4 / 5.5 / 10.4 的全部地基。**已提升为独立小节，且为必做项。**

### 0-A 系统 API 四件套（【通用】，做到够用即可）

| 编号 | 小项目 | 要练的点 | 验收标准（客观判据） | 产出物 |
|---|---|---|---|---|
| 0.1 | 纯 Win32 窗口（不用资源文件） | `WNDCLASSEX` / `RegisterClassEx` / `CreateWindowEx` / `GetMessage` / `TranslateMessage` / `DispatchMessage` | 程序能跑；**用 3 句话 + 一张截图说明 `GetMessage` 返回 0 与 -1 的区别**（0 = `WM_QUIT`，-1 = 出错需查 `GetLastError`，且此时消息内容未定义） | 源码 |
| 0.2 | ANSI → Unicode 全量切换 | 字符集、`W`/`A` 后缀、`MultiByteToWideChar` / `WideCharToMultiByte` | 项目属性里字符集设为「使用 Unicode 字符集」，全代码 `TCHAR`/`wchar_t`；能在 3 句话内解释「为什么安全工具里的字符串常是 wide」（内核与多数 `Nt*` 接口以 `UNICODE_STRING` 为准，A 版 API 内部要转换，hook 时对不上） | 源码 |
| 0.3 | **错误码翻译器（复用率最高，第一个做成静态库）** | `GetLastError` / `FormatMessage` / `LocalFree` | 封装 `void PrintWin32Error(LPCTSTR apiName)`，任何 API 失败能一行打印出人类可读原因；后续**所有项目**统一调用它 | `common/error.cpp` |
| 0.4 | 句柄实验 | 打开文件 / 进程后打印句柄值，多次打开对比 | 能说明「句柄是进程私有句柄表的索引，不是指针」；能解释为什么必须「句柄值 + 进程 ID」才能定位对象（句柄值在另一进程里无意义） | 源码 + 3 句说明 |

### 0-B PE 结构（【核心·必做】5.4 / 5.5 / 10.4 的地基）

**要求：不背结构体，只要求能用代码读出来。**

| 编号 | 小项目 | 要练的点 | 验收标准（客观判据） | 产出物 |
|---|---|---|---|---|
| 0.5 | PE 头解析器 | `IMAGE_DOS_HEADER` → `e_lfanew` → `IMAGE_NT_HEADERS`（`FileHeader` / `OptionalHeader`） | 打印 `Machine`、`NumberOfSections`、`AddressOfEntryPoint`、`ImageBase`、`SizeOfImage`、`Subsystem` | `common/pe.cpp` |
| 0.6 | **节表遍历器** | `IMAGE_SECTION_HEADER` 数组 | 以表格输出每个节的 `Name` / `VirtualAddress` / `VirtualSize` / `SizeOfRawData` / `PointerToRawData` / `Characteristics`（含 `IMAGE_SCN_MEM_EXECUTE` 等标志）；**能指出哪两个值不相等以及为什么**（文件对齐 0x200 vs 内存对齐 0x1000） | 同 0.5 |
| 0.7 | **导入表遍历器** | `IMAGE_IMPORT_DESCRIPTOR`、`OriginalFirstThunk` vs `FirstThunk`、`IMAGE_THUNK_DATA`、按序号导入（`IMAGE_ORDINAL_FLAG`） | 打印每个 DLL 及其函数名；**能说清 `OriginalFirstThunk`（INT，磁盘上的名字表）与 `FirstThunk`（IAT，加载后被地址覆盖）在磁盘和内存中的差异**——这是 6.1 IAT Hook 的直接前提 | 同 0.5 |
| 0.8 | 导出表 + 重定位表（**为 5.5 预埋**） | `IMAGE_EXPORT_DIRECTORY`、`IMAGE_BASE_RELOCATION`（12 位偏移 + 4 位类型） | 能列出某 DLL 的导出函数名与 RVA；能遍历重定位块并打印 `Type=3(HIGHLOW)` / `Type=10(DIR64)` 的条目数量 | 同 0.5 |

> **0.5–0.8 产出的 `pe.cpp` 是 5.4/5.5 直接复用的代码。这里多花的时间，会在模块 5 连本带利省回来——如果 5.5 卡住，先回头检查 0.6/0.7/0.8 是否真的写通了。**

---

## 模块 1：进程与线程（【核心】）

> 建议顺序：枚举 → 创建 → 同步 → 远程操作。
> **1.3 定位修正：它是「纯并发练习」，与安全主线耦合弱，保留但别过度投入**（价值在于体会竞态，不在 100 万条压测本身）。

| 编号 | 项目 | 关键 API | 验收标准（客观判据） | 检测视角产出 |
|---|---|---|---|---|
| 1.1 | 进程管理器（命令行版） | `CreateToolhelp32Snapshot`、`Process32First/Next`、`QueryFullProcessImageName`、`NtQueryInformationProcess`（取命令行 / 父进程 / PEB）、`IsWow64Process2` | 输出表格：PID、父 PID、路径、命令行、32/64 位、完整性级别；**能按父 PID 打印出树形结构（用缩进或 `├─` 表示层级）** | 无（观察类项目） |
| 1.2 | 线程枚举器 | `Thread32First/Next`、`OpenThread`、`SuspendThread`/`ResumeThread`、`GetThreadContext` | 列出目标进程所有线程的 TID、起始地址、优先级、状态；**挂起 3 秒再恢复，目标进程无异常**；能判断「起始地址落在哪个模块范围内」 | 起始地址不属于任何模块 → 检出远程线程（与 10.1 联动） |
| 1.3 | 生产者-消费者队列（【通用】） | `CreateThread`、`CRITICAL_SECTION`、`Semaphore`、`Event`、`WaitForMultipleObjects` | 4 线程压测 100 万条**计数守恒**（生产数 = 消费数，无重复无丢失），程序自行打印校验结果；**故意去掉锁后再跑一次，能描述出观察到的具体错乱现象**（如计数偏差、崩溃在哪个函数） | 无 |
| 1.4 | 挂起启动 + 修改命令行（【核心】） | `CreateProcess(CREATE_SUSPENDED)`、`ReadProcessMemory`、`NtQueryInformationProcess(ProcessBasicInformation)` 取 PEB → `ProcessParameters` → `CommandLine` | 在目标执行第一条指令前改掉 PEB 里的命令行；**用 1.1 的进程管理器读回来，能看到被改后的命令行**（自证闭环） | 命令行与磁盘路径不符 → 检出（`detect/peb-cmdline-rewrite.yar` 或 Sigma 草稿） |
| 1.5 | 远程线程（只调用无害函数） | `OpenProcess`、`VirtualAllocEx`、`WriteProcessMemory`、`CreateRemoteThread` | 记事本里多出一个执行 `Sleep` 的线程；**在 Process Hacker 的线程页截图，能看到起始地址不在任何模块内**；关闭句柄后线程自行退出 | `detect/remote-thread.yar`（按线程起始地址不在模块区间判定） |
| 1.6 | APC 注入 | `QueueUserAPC`、`OpenThread` | 用**自己写的「会 `SleepEx(..., TRUE)` 的靶线程」**做靶子，线程进入可警报等待时执行你的 APC 并弹窗；能说明「为什么对普通计算型线程无效」 | APC 队列非空 / 线程起始地址异常 → 检出 |
| 1.7 | **（新增）WOW64 与位数匹配自检** | `IsWow64Process2`、`Wow64DisableWow64FsRedirection`、枚举模块时 32/64 进程的可见性差异 | 用 x64 与 Win32 两套配置各跑一次：**32 位进程看不到 64 位进程的模块列表**；32 位进程调用 `OpenProcess` 打开 64 位进程后 `CreateRemoteThread` 的失败原因能被错误码翻译器说清（位数不匹配） | 位数不匹配导致的失败日志 → 反过来理解检测点 |

---

## 模块 2：内存管理

| 编号 | 项目 | 关键 API | 验收标准（客观判据） | 检测视角产出 |
|---|---|---|---|---|
| 2.1 | 内存浏览器 | `VirtualQueryEx`、`ReadProcessMemory`、`MEMORY_BASIC_INFORMATION` | 打印所有内存区域：基址 / 大小 / `State` / `Protect` / `Type`；**能在一块内存上指出「这块是镜像（`MEM_IMAGE`）、这块是私有堆（`MEM_PRIVATE`）」并说明判断依据** | 无（基础能力） |
| 2.2 | 特征码扫描器（简化版 CE） | 上述 + 自写 Boyer-Moore 或朴素匹配 | 在目标进程中找到指定字节序列地址并打印；支持「改值再搜」（二次搜索缩小范围）；**扫 100MB 内存耗时能接受（打印耗时）** | 无 |
| 2.3 | **RWX 检测器（【核心】EDR 最基本检测项）** | `VirtualQueryEx` + `PAGE_EXECUTE_READWRITE` / `MEM_PRIVATE` + 可执行 组合 | 扫描全系统进程，输出可疑可执行内存区域表；**跑一遍正常系统，误报数量能说清来源**（如 JIT 引擎、某些驱动的私有可执行页） | `detect/rwx-private-region.yar` / Sigma |
| 2.4 | 本地 shellcode 加载器（两种写法对比） | `VirtualAlloc`、`RtlMoveMemory`、`VirtualProtect`、`CreateThread` | 写法 A（RWX 一把梭）与写法 B（RW → 写入 → `VirtualProtect` 成 RX）各跑一次；**用 2.3 检测两次，截图对比命中情况**，并说明「B 更隐蔽但仍留下 `MEM_PRIVATE + RX` 痕迹」 | 2.3 的两次检测截图对比报告 |
| 2.5 | 内存映射文件（【通用】） | `CreateFileMapping`、`MapViewOfFile` | 两个进程共享一块内存并互相同步；**用 2.1 观察它在目标进程里的 `Type` 是 `MEM_MAPPED`**，并记录共享段名称（可被枚举） | 命名共享内存可枚举 → 检出点 |
| 2.6 | 堆喷射 demo（【利用向·可选】） | `HeapAlloc` / `VirtualAlloc` 循环 | 连续分配大量同尺寸块，用 VMMap / Process Hacker 看地址分布，**能说明「为什么地址可预测」以及这对利用意味着什么** | 无 |

---

## 模块 3：文件与注册表

| 编号 | 项目 | 关键 API | 验收标准（客观判据） | 检测视角产出 |
|---|---|---|---|---|
| 3.1 | ADS 工具 | `CreateFile("file:stream")`、`FindFirstStreamW` | 往文件藏数据、枚举出所有 ADS 流；**能在 `dir /r` 与自己的工具输出之间对上号** | `detect/ads-usage.yml`（可执行文件带非标准流） |
| 3.2 | 时间戳伪造 / 还原 | `GetFileTime` / `SetFileTime` | 改创建 / 修改 / 访问时间后再改回原值；**先备份原值再还原，进程退出后时间戳与原始一致（截图对比）** | 「时间戳不可信」的结论记录 |
| 3.3 | 目录监控器（【通用】，为模块 6 沙箱打底） | `ReadDirectoryChangesW` + 重叠 I/O（`OVERLAPPED` + `GetOverlappedResult`） | 实时打印指定目录的增 / 删 / 改 / 重命名，**字段包含完整路径与动作类型**；连续操作 100 次不丢事件 | 无（能力项目） |
| 3.4 | **注册表持久化枚举器（【核心】）** | `RegOpenKeyEx`、`RegEnumKeyEx`、`RegEnumValue` | 扫完 `Run` / `RunOnce` / `Services` / `Winlogon` / `IFEO` / `AppInit_DLLs` / `ComHijack` 等自启动点，**输出统一表格（位置 / 名称 / 值 / 是否有效）**，且与 `autoruns` 结果能对上一部分 | `detect/persistence-run-key.yml` 等 Sigma 草稿 |
| 3.5 | **注册表 / 文件重定向实验（【核心】漏检高发区）** | `RegOpenKeyEx` + `KEY_WOW64_64KEY` / `KEY_WOW64_32KEY`、`Wow64DisableWow64FsRedirection` | 用 Win32 配置跑程序，**演示 32 位进程看到的 `System32` 与 64 位不同**；演示同一路径下 `Wow6432Node` 与原生键的差异；能说明「这就是很多安全工具漏检的原因」 | 重定向导致漏检的对照表 |
| 3.6 | 文件锁与独占访问 | `CreateFile` 的 `dwShareMode` | 演示「为什么有的文件删不掉 / 读不了」；**写一个「谁占用了这个文件」的检测小工具**（尝试各种共享模式打开，据失败码判断占用类型） | 无 |

---

## 模块 4：IPC 与同步对象（【核心】，横向移动 / 单实例 / C2 都靠它）

| 编号 | 项目 | 关键 API | 验收标准（客观判据） | 检测视角产出 |
|---|---|---|---|---|
| 4.1 | 命名管道 C2（本地教学版） | `CreateNamedPipe`、`ConnectNamedPipe`、`CreateFile("\\\\.\\pipe\\xxx")`、`ReadFile`/`WriteFile` | 客户端发命令，服务端执行 `whoami` 回传（用 `CreateProcess` + 管道重定向，或 `_popen`）；**再用 `FindFirstFile("\\\\.\\pipe\\*")` 枚举出所有管道并截图** | `detect/named-pipe-c2.yml`（非常规管道名 + 父进程关系） |
| 4.2 | 单实例锁 | `CreateMutex` + `ERROR_ALREADY_EXISTS` | 程序只能开一个；**能说明恶意软件用 Mutex 名做「感染标记」的原理，并写出枚举全局命名对象的思路** | 可疑 Mutex 名 → 检出点 |
| 4.3 | 剪贴板监听器 | `SetClipboardViewer`、`WM_DRAWCLIPBOARD`、`GetClipboardData` | 剪贴板一变就打印内容（文本 + 图片格式判断）；**能说清「为什么这是个零成本窃取面」以及 `AddClipboardFormatListener` 的现代替代** | 无窗口进程监听剪贴板 → 检出点 |
| 4.4 | WM_COPYDATA 通信 | `SendMessage(WM_COPYDATA)`、`COPYDATASTRUCT` | 两个进程传结构体（含字符串与整型）；**能解释「任何进程都能给你发消息」为什么是攻击面**（可被伪造指令 / 隐蔽配置下发） | 无 |
| 4.5 | 共享内存 + 事件 | `CreateFileMapping` + `CreateEvent` | 实现比 WM_COPYDATA 更快的数据通道（双向 + 事件通知），**并写一段「两者被检测难度对比」的结论**（共享内存需扫句柄 / 命名对象，WM_COPYDATA 需窗口消息监控） | 对比结论 |

---

## 模块 5：DLL 与代码注入（【核心】，安全向最重的一块）

> **本模块预算按其他模块的双倍预留。允许降级实现，但降级必须写进 README 说明「当前不支持什么」。**

| 编号 | 项目 | 关键 API | 验收标准（客观判据） | 检测视角产出 |
|---|---|---|---|---|
| 5.1 | 正常 DLL 注入（LoadLibrary 法） | 1.5 的四个 API + `GetProcAddress("LoadLibraryW")` | 把自写 DLL 注入靶进程，`DllMain` 里弹窗；**注入后该 DLL 出现在模块列表中（截图）** | 模块列表出现非签名 / 非预期路径 DLL → 检出 |
| 5.2 | DLL 劫持 PoC | 依赖 DLL 搜索顺序（当前目录 → 系统目录 → PATH） | 用 Procmon 找一个出现 `NAME NOT FOUND` 的缺失 DLL，放同名 DLL，程序启动时加载你的；**能说清「为什么新版 Windows 默认搜索顺序变了」以及 `SetDefaultDllDirectories` 的作用** | 劫持路径（用户可写目录 + 系统 DLL 名）→ 检出点 |
| 5.3 | 全局钩子注入 | `SetWindowsHookEx(WH_KEYBOARD)` + DLL 导出 `KeyboardProc` | 在另一个进程里按键，被注入的 DLL 记录到日志文件；**能说明为什么全局钩子只能注入同位数进程**（与 1.7 呼应） | 全局钩子 + DLL 路径异常 → 检出点 |
| 5.4 | **Process Hollowing 完整版（【断崖 1】）** | `CREATE_SUSPENDED` + `NtUnmapViewOfSection` + 写 PE + `SetThreadContext` + `ResumeThread` | 用一个无害 exe（自己写的 MessageBox 程序）当外壳，跑起另一个 exe 的行为；**Process Hacker 中：进程名 / 路径是外壳，但模块列表与内存镜像是被掏空后写入的**（截图对比） | `detect/hollowing.yar`（路径与内存镜像不一致 / `ImageBase` 与磁盘不符） |
| 5.5 | **手动映射 DLL（【断崖 2·最高】）** | 自解析 PE：节表映射、重定位、导入表修复、`DllMain` 调用 | 不调 `LoadLibrary`，DLL **不出现在模块列表里**（截图）；`DllMain` 正常执行；**用 2.3 检测命中**。<br>**降级路径（必须按顺序）：**<br>5.5a 无重定位 / 无 TLS / 无异常表的简单 DLL<br>5.5b 加重定位（`Type 10` on x64）<br>5.5c 加 TLS 回调<br>5.5d 补 x64 `.pdata` 异常表（不修会导致异常处理直接崩） | 内存中有 MZ/PE 头但不在模块链表 → 检出（10.1 的「未链接模块」） |
| 5.6 | 反射式 DLL 加载 | 5.5 的封装 + 把 DLL 当数据传入 | 一个 exe 内嵌 DLL 字节（资源或数组），运行时自加载并调导出函数；**说明它相比 5.5 的差别（多了「自举」与参数传递的 stub）** | 同上 |
| 5.7 | **注入检测器（【核心·交付物】）** | 枚举模块（`EnumProcessModules` / PEB `Ldr`）、模块路径、签名（`WinVerifyTrust`）、内存中 MZ 扫描 | 对 5.1–5.6 全部命中；**对一组正常程序（如 20 个系统进程）零误报**；输出表格：PID / 模块 / 命中规则 / 证据 | 本项目的检测规则即产出 |
| 5.8 | **（新增）WOW64 注入一致性实验** | x64 ↔ Win32 交叉注入、`NtWow64ReadVirtualMemory64` / `NtWow64QueryInformationProcess64` | 记录 4 种组合（64→64、32→32、64→32、32→64）各自的成功 / 失败与原因；**能解释为什么跨位数注入要写 WOW64 专用辅助函数** | 「只扫 64 位进程」的工具会漏掉什么 → 结论 |

---

## 模块 6：Hook 与 API 拦截

| 编号 | 项目 | 关键 API | 验收标准（客观判据） | 检测视角产出 |
|---|---|---|---|---|
| 6.1 | IAT Hook | 解析导入表（复用 0.7）、改 `IAT` 表项 | Hook 住自己进程的 `MessageBoxA`，改成输出自定义内容；**说明「IAT Hook 为什么对 `GetProcAddress` 动态取址的调用无效」** | IAT 项不落在对应模块区间 → 检出 |
| 6.2 | Inline Hook（5 字节 jmp） | `VirtualProtect` + 覆盖函数头 + trampoline 恢复原逻辑 + **指令长度反汇编** | Hook `CreateFileW`，打印所有被打开的文件路径（微型沙箱雏形）；**必须处理「被覆盖的 5 字节是完整指令」**，否则要按指令长度覆盖并整体搬运；`trampoline` 中执行到被搬走的跳转要正确 | 函数头前 5 字节为 `E9` / `FF 25` → 检出（6.3 实现） |
| 6.3 | **Hook 检测器（【核心】）** | 对比磁盘上 DLL 的代码段 vs 内存中的代码段；检查函数头是否被改（`E9`/`FF25`/`push-ret`） | 对 6.1 / 6.2 都能报出；**能区分「合法 hotpatch（微软自己的热补丁，前后指令完整且可回滚）」与「异常修改」**；对 20 个系统进程零误报 | 本项目规则即产出 |
| 6.4 | 用 Detours 重做 6.2 | Microsoft Detours 库 | 同样的文件监控，代码量减少；**写一段「Detours 帮你处理了哪些边界」**（按指令长度搬运、并发安全、`DetourTransactionCommit` 的线程冻结） | 无 |

---

## 模块 7：调试、异常与反调试

> **顺序纪律：先写检测（7.2），再写绕过（7.3）。不要混着写。**

| 编号 | 项目 | 关键 API | 验收标准（客观判据） | 检测视角产出 |
|---|---|---|---|---|
| 7.1 | **迷你调试器（【核心】）** | `CreateProcess(DEBUG_ONLY_THIS_PROCESS)`、`WaitForDebugEvent`、`ContinueDebugEvent`、`GetThreadContext`/`SetThreadContext` | 能下软件断点（改 `0xCC` 并**记录 / 恢复原字节**）、单步（`EFLAGS.TF`）、打印寄存器、正确处理 `EXCEPTION_BREAKPOINT`（**必须 `EIP-1` 回退**）；调试一个自己写的崩溃程序，能停在崩溃指令上 | 无（能力项目，但 10.5 的基础） |
| 7.2 | 反调试手法集（10 种） | `IsDebuggerPresent`、`CheckRemoteDebuggerPresent`、PEB `BeingDebugged`、`NtQueryInformationProcess`（`ProcessDebugPort` / `ProcessDebugFlags` / `ProcessDebugObjectHandle`）、`NtSetInformationThread(HideFromDebugger)`、时间差检测、硬件断点检测（`Dr0-Dr7`，用 `GetThreadContext`）、`OutputDebugString` 异常法、`NtQuerySystemInformation` 调试对象枚举 | **每种手法一个独立函数**，主程序依次执行并打印「是否发现调试器」；**用 7.1 的调试器附加，逐个验证「是否真的返回了正确结果」**（表格：手法 / 预期 / 实测） | 无 |
| 7.3 | 绕过练习 | 改 PEB、Hook API、改返回值、清 `Dr` 寄存器 | 7.1 的调试器能顺利通过 7.2 的**全部**检测；**每个绕过写一句「它自身留下了什么痕迹」** | 绕过手段的痕迹清单 |
| 7.4 | VEH 异常处理 | `AddVectoredExceptionHandler` | 用异常实现「隐藏的断点」/ 反单步，理解为什么 VEH 常被恶意软件用来对抗调试；**说明 VEH（首次机会）与 SEH（结构化异常）的处理时序差异** | VEH 注册行为 → 检出点 |

---

## 模块 8：服务、令牌与权限

| 编号 | 项目 | 关键 API | 验收标准（客观判据） | 检测视角产出 |
|---|---|---|---|---|
| 8.1 | 写一个 Windows 服务（【通用】） | `OpenSCManager`、`CreateService`、`StartService`、`ServiceMain`、`RegisterServiceCtrlHandler` | 能安装 / 启动 / 停止 / 卸载，服务里写日志文件；**能说明「服务进程调试为什么不能用 F5」以及正确的附加方式**（`Image File Execution Options` 或 `DebugService`） | 无 |
| 8.2 | 提权实验 | `OpenProcessToken`、`LookupPrivilegeValue`、`AdjustTokenPrivileges(SeDebugPrivilege)` | 提权前后分别 `OpenProcess(lsass, PROCESS_QUERY_LIMITED_INFORMATION)`，**观察 `ERROR_ACCESS_DENIED` 的变化**（只读打开、看一眼就关、不读内存） | 令牌特权变更 → 检测点（事件 4672 思路） |
| 8.3 | 令牌复制 | `OpenProcessToken` + `DuplicateTokenEx` + `CreateProcessAsUser` | 用另一个用户的令牌启动进程；**写清它留下的日志痕迹（4624 / 4688 以及 `SeAssignPrimaryToken`）** | 令牌类型 / 登录类型异常 → 检出点 |
| 8.4 | 权限 / 完整性检查器 | `GetTokenInformation`（`TokenElevation` / `TokenIntegrityLevel` / `TokenGroups`、`TokenPrivileges`） | 打印当前进程的完整性级别（Low / Medium / High / System）与特权列表，**与 Process Hacker 的对应页逐项对照一致** | 无 |
| 8.5 | 服务路径劫持检测（【核心】） | 枚举 `HKLM\SYSTEM\CurrentControlSet\Services` 的 `ImagePath` | 找出「路径含空格且未加引号」的服务（经典提权点）；**顺带检查服务二进制是否在用户可写目录、是否未签名** | 本项目规则即产出 |

---

## 模块 9：网络（【通用·可选，建议最后做或按需裁掉】）

> **定位修正：本模块与主线（注入 / 检测）零耦合。除非目标包含 C2 或网络侧检测，否则做到 9.1、9.5 即可。**

| 编号 | 项目 | 关键 API | 验收标准（客观判据） | 优先级 |
|---|---|---|---|---|
| 9.1 | TCP 客户端 / 服务端 | `WSAStartup`、`socket`、`bind`、`listen`、`accept`、`connect` | 本地回环互通；能处理多客户端（`select` 或每连接一线程） | 必做（C2 基础） |
| 9.2 | 端口扫描器 | 非阻塞 `connect` + `select` | 扫 `127.0.0.1` 1–1024，输出开放端口，打印总耗时 | 可选 |
| 9.3 | HTTP 下载器 | `WinHttpOpen` / `WinHttpSendRequest` 或 `InternetOpen` | 下载文件到本地，能改 User-Agent；**说明「为什么 UA / `Accept-Language` / TLS 指纹是检测点」** | 可选 |
| 9.4 | 反弹 shell（教学，纯本地） | 9.1 + `CreateProcess` 重定向 stdin/stdout 到 socket | 本机两个进程之间执行命令并回传；**重点记录「子进程继承了 socket 句柄」这一检测特征**（句柄继承链） | 可选 |
| 9.5 | 网络连接枚举（【核心·检测向】） | `GetExtendedTcpTable`（iphlpapi）、`GetExtendedUdpTable` | 列出所有 TCP 连接与对应 PID，**与 `netstat -ano` 对照一致** | 必做 |

> 全部限制在 `127.0.0.1` 或你自己的虚拟机内网。

---

## 模块 10：综合项目

**挑 2–3 个做就够写简历；其中 10.1 建议必做，因为它把所有检测能力收口成一个交付物。**

| 编号 | 项目 | 整合内容 | 验收标准（客观判据） |
|---|---|---|---|
| 10.1 | **注入检测器 v2（建议必做）** | 2.3 RWX 扫描 + 1.2 远程线程枚举（起始地址不在任何模块）+ 5.7 模块路径 / 签名异常 + 未链接模块检测（PEB `Ldr` 遍历 vs `VirtualQueryEx` 发现的 MZ 头对比） | 对 5.1–5.6 全部命中；对一组正常程序零误报；输出结构化报告（JSON 或表格） |
| 10.2 | 迷你沙箱 | 6.2 的 Inline Hook 拦 `CreateFileW` / `RegSetValueEx` / `connect` / `CreateProcessW`，行为记录成 JSON | 跑一个下载来的样本，输出行为报告；报告里的行为能用 Procmon 侧证 |
| 10.3 | 持久化全量检测器 | 3.4 + 8.5 + 计划任务（COM / `schtasks`）+ WMI 订阅（`__EventFilter` / `CommandLineEventConsumer`） | 输出一份「自启动清单」，与 `autoruns` 的差异项能逐条解释 |
| 10.4 | 迷你 PE 分析器 | 0.5–0.8 + 熵值计算 + 可疑节名（`.upx` / `.aspack`）+ 加壳判定 | 对 3 个已知加壳样本与 3 个正常程序判定正确；熵值分节输出 |
| 10.5 | 迷你调试器 v2 | 7.1 + Capstone 反汇编当前指令 + 内存断点（`PAGE_GUARD`） | 能在断点命中时打印当前指令与前后 5 条；内存断点命中后正确恢复页保护 |

---

## 附录 A：性价比最高的主线路径（推荐先走这条）

> 如果只做一条线，走这个闭环——约等于全量的 40%，但每一步互相验证，认知链完整。

```
0.3 → 0.5 → 0.7 → 1.1 → 1.4 → 2.1 → 2.3 → 5.1 → 5.4 → 5.7 → 6.1 → 6.2 → 6.3 → 10.1
```

**互相验证关系（这是这条路线的精髓）：**

- 2.3 检测 5.4 的注入结果
- 5.7 检测 5.1 的模块
- 6.3 检测 6.2 的 hook
- 10.1 把上面全部收口

走完后你拥有「注入 → 检测 → 反检测」的完整认知，而不是十个孤立的小 demo。

---

## 附录 B：统一靶进程规范（v1 缺失，必须补上）

v1 里 1.5 / 1.6 / 5.1 / 6.x 一会儿 notepad 一会儿自写程序，不可复现。**统一用一个自写靶程序：**

**`target/target.exe` 必须具备：**

1. 一个主窗口 + 正常消息循环（能被 4.3 / 4.4 / 5.3 当靶子）
2. 一个**后台工作线程**，内部循环 `SleepEx(1000, TRUE)`（能被 1.6 APC 注入命中）
3. 周期性调用 `CreateFileW` 打开一个固定路径（能被 6.2 / 6.3 观察到）
4. 启动时写一行日志到 `target/target.log`（记录 PID、启动时间、加载的模块数）
5. 提供 `--sleep` 参数，便于 1.2 挂起 / 恢复实验

> 所有注入类项目只打这个靶进程 + 本机 notepad。**不对任何系统进程操作。**

---

## 附录 C：仓库骨架与 VS 工程约定

### C.1 目录结构

```
WinSecLab/
├─ WinSecLab.sln
├─ common/                     # 静态库项目（最先写）
│  ├─ common.vcxproj
│  ├─ error.h / error.cpp      # 0.3 错误码翻译器
│  ├─ pe.h / pe.cpp            # 0.5–0.8 PE 解析
│  ├─ handle.h                 # RAII 句柄封装（可选）
│  └─ log.h / log.cpp          # 统一日志输出（带时间戳）
├─ target/                     # 靶进程（先写，所有注入项目打它）
│  └─ target.vcxproj
├─ m01-process/
│  ├─ 1.1-process-manager/
│  │  ├─ 1.1-process-manager.vcxproj
│  │  ├─ main.cpp
│  │  └─ README.md             # 记录：做了什么 / 卡在哪 / 怎么验证
│  ├─ 1.2-thread-enumerator/
│  └─ ...
├─ m05-injection/
│  ├─ 5.1-loadlibrary-inject/
│  │  ├─ 5.1-loadlibrary-inject.vcxproj   # 注入器 exe
│  │  ├─ payload/                          # 被注入的 DLL 项目
│  │  ├─ main.cpp
│  │  └─ README.md
│  └─ ...
├─ detect/                     # 【强制】所有检测产出物
│  ├─ yara/
│  └─ sigma/
├─ notes/                      # 「检测视角」文字结论
└─ _checklist.md               # 全项目进度勾选表
```

### C.2 VS 工程约定

| 项 | 设置 |
|---|---|
| 项目类型 | 全部选「空项目」，语言 C++，**不用 CMake** |
| 配置 | 每个 exe 项目保留 `Debug|x64`、`Release|x64`，**另建 `Debug|Win32` 用于 1.7 / 3.5 / 5.8 的位数实验** |
| 字符集 | 项目属性 → 高级 → 字符集 = **使用 Unicode 字符集**（0.2 之后一律如此） |
| 公共头文件 | `common` 项目属性 → C/C++ → 常规 → 附加包含目录 = `$(SolutionDir)common` |
| 链接 | 优先用 `#pragma comment(lib, "xxx.lib")` 简化工程配置（`psapi.lib`、`iphlpapi.lib`、`ntdll.lib`、`winhttp.lib`、`wintrust.lib`） |
| 警告 | `/W4` 为主；注入 / Hook 类项目可降到 `/W3`，但不要关警告 |
| 输出目录 | 全部项目输出到 `$(SolutionDir)bin\$(Configuration)\$(Platform)\`，便于互相调用 |
| 调试 | 需要多进程调试时：解决方案属性 → 启动项目 → 选「多个启动项目」，同时指定注入器与靶进程 |
| 符号 | 调试 → 符号 → 添加 `srv*https://msdl.microsoft.com/download/symbols`（看系统调用栈必需） |

### C.3 几个一定会踩的 VS 细节

| 现象 | 原因 / 处理 |
|---|---|
| `GetThreadContext` 返回 `ERROR_INVALID_PARAMETER` / 栈错乱 | `CONTEXT` 必须 16 字节对齐：`__declspec(align(16)) CONTEXT ctx;` |
| x64 下 `CreateRemoteThread` 编译报函数指针类型不匹配 | 用 `LPTHREAD_START_ROUTINE` 强转，或换成 `CreateRemoteThreadEx` |
| 32 位配置下 `IMAGE_NT_HEADERS` 解析 64 位 DLL 失败 | 用 `IMAGE_NT_HEADERS32/64` 显式区分，别依赖 `IMAGE_NT_HEADERS` 宏 |
| 注入后目标进程崩溃，没有任何提示 | 先 `DebugActiveProcess` 附加，或看 Windows 事件查看器的应用程序错误记录；这一步会逼你学会 7.1 |
| 静态库里的 `PrintWin32Error` 在中文系统输出乱码 | 控制台 `_setmode(_fileno(stdout), _O_U16TEXT)` 或统一走 `WideCharToMultiByte(CP_UTF8)` |

---

## 附录 D：环境与工具（保留 v1 精华）

- **环境**：Visual Studio + 一台**已快照**的 Win10 x64 虚拟机。靶子优先自写程序，其次老版本软件；**绝不拿系统关键进程练手**。
- **工具**：Process Hacker / System Informer、Procmon、x64dbg、API Monitor、VMMap。
- **每个项目做完都要「从外面看一遍」**：用上面工具观察自己的程序留下了什么痕迹。这条纪律比多写 1000 行代码更能涨直觉。

**文档查阅姿势（v1 的正确建议，保留）：**

- MSDN：只看 **签名 + Parameters + Return value + Remarks** 四段，其余跳过
- 结构体：查 **Vergilius Project**（比 MSDN 全，有各版本差异）
- 未文档化 API：`ntinternals.net` + **ReactOS 源码**
- 《Windows Internals》：**当字典，不当教材**。遇到「为什么」再翻对应章节

---

## 附录 E：常见卡点排查表（新增）

| 卡在哪 | 先查这三件事 |
|---|---|
| 注入成功但目标没反应 | ① 调用约定是否一致（x64 统一，x86 要 `WINAPI`）② `WriteProcessMemory` 是否真的写完（查 `lpNumberOfBytesWritten`）③ 目标是否 32/64 位不匹配 |
| 远程线程立刻退出 | ① 函数地址是否是「目标进程里的地址」（不能传本进程的指针）② `CreateRemoteThread` 的参数是否被目标正确解引用（要 `VirtualAllocEx` 分配参数内存） |
| Hollowing 后进程不启动 | ① 入口点 RVA 是否基于**新**的 `ImageBase` 计算 ② 是否忘了改 PEB 里的 `ImageBaseAddress` ③ 是否漏改 `ThreadContext.Rcx`（x64 的第一个参数） |
| 手动映射 DLL 崩在 `DllMain` | ① IAT 是否全部填充（用 `OriginalFirstThunk` 遍历，别用 `FirstThunk`）② 重定位是否因为「实际加载基址 = 首选基址」而跳过但实际上不是 ③ x64 是否漏修 `.pdata` |
| Inline Hook 目标偶发崩溃 | ① 覆盖的 5 字节是否切断了指令 ② 多线程同时进入 hook 时是否加锁 / 用 `SuspendThread` 冻结其他线程 ③ `VirtualProtect` 后是否恢复原保护属性 |
| 检测器误报太多 | ① 是否把 JIT 页当恶意（`.NET` / V8 有私有可执行页）② 模块判断是否只比对了路径字符串（应比对内存区间）③ 是否处理了 `MEM_MAPPED` 的可执行段 |

---

## 附录 F：学习方式（v1 精华 + 整改）

**保留：**

- **做完 60% 就进下一模块**，剩下的当「回头作业」。很多知识点在后面的模块会自然再遇到。
- **每个项目强制写「检测视角」**——这是安全向与普通开发向最大的区别，也是面试最容易被问的点。

**整改：**

1. **「检测视角」必须有产出物，不能只是「想一下」。** 完成攻击项目后立刻写 3–5 行 YARA 或 Sigma 存进 `detect/`。这是把「我觉得我懂了」变成「我能证明我懂了」的唯一办法。
2. **验收标准去主观化。** v1 里「能说清」「能看出」这类表述一律改成「能用 N 句话 + 一张 Process Hacker 截图 / 一份输出表格证明」。
3. **卡住超过一天就跳过**，但在 `_checklist.md` 里记下「卡在哪、推测原因」，后面回来时带着新知识重看。
4. **每个项目一份 `README.md`**，三行就够：做了什么 / 怎么验证 / 留了什么痕迹。

---

## 附录 G：本版相对 v1 的整改清单

| # | 整改点 | 原因 |
|---|---|---|
| 1 | **PE 结构从「模块 0 表格下的一句话」提升为独立小节 0-B（0.5–0.8）** | 它是 5.4 / 5.5 / 10.4 的全部地基 |
| 2 | **新增 0.1 三条线拆分表（通用 / 攻防 / 利用向）** | v1 混装三条线，不分清会浪费大量精力 |
| 3 | **模块 9（网络）标注为可选，建议最后做** | 与注入 / 检测主线零耦合 |
| 4 | **1.3 标注为「纯并发练习」** | 与安全主线耦合弱，价值在体会竞态而非压测本身 |
| 5 | **新增附录 B：统一靶进程 `target.exe` 规范** | v1 靶子不统一，实验不可复现 |
| 6 | **所有攻击项目强制产出 `detect/` 下的 YARA / Sigma** | 把「检测视角」从口头变成交付物 |
| 7 | **所有验收标准改为客观判据**（截图 / 表格 / 零误报 / 计数守恒） | v1 主观项过多，容易自欺 |
| 8 | **模块 5 标注「双倍预算」+ 5.5 给出 a/b/c/d 四级降级路径** | 5.5 是整份清单的放弃点 |
| 9 | **新增 5.8：WOW64 注入一致性实验；新增 1.7：WOW64 位数匹配自检** | x86/x64 混用是安全工具漏检的高发区 |
| 10 | **新增附录 A：性价比主线路径 + 互相验证关系** | 给出「只做 40% 也能形成闭环」的可行解 |
| 11 | **新增附录 C：VS 工程约定与踩坑表**（替代原计划的 CMake 方案） | 用户使用 Visual Studio，不用 CMake |
| 12 | **新增附录 E：常见卡点排查表** | 这类项目 90% 时间花在「为什么没生效」 |
| 13 | **移除全部时间估算**（原「半天到一天」等） | 时间点无参考价值，难度用「断崖」分级表达更准 |
| 14 | **结构体查询去 Vergilius，未文档化 API 去 ReactOS**（保留 v1，并在附录 D 集中） | v1 的建议是对的，集中成一处便于查阅 |

---

## 进度表（复制到 `_checklist.md` 使用）

### 模块 0
- [ ] 0.1 纯 Win32 窗口（GetMessage 0 / -1）
- [ ] 0.2 Unicode 全量切换
- [ ] 0.3 错误码翻译器 → `common/error.cpp`
- [ ] 0.4 句柄实验
- [ ] 0.5 PE 头解析器
- [ ] 0.6 节表遍历器
- [ ] 0.7 导入表遍历器
- [ ] 0.8 导出表 + 重定位表

### 模块 1
- [ ] 1.1 进程管理器 ｜ [ ] 1.2 线程枚举器 ｜ [ ] 1.3 生产者消费者
- [ ] 1.4 挂起启动 + 改命令行 ｜ [ ] 1.5 远程线程 ｜ [ ] 1.6 APC 注入 ｜ [ ] 1.7 WOW64 自检

### 模块 2
- [ ] 2.1 内存浏览器 ｜ [ ] 2.2 特征码扫描 ｜ [ ] 2.3 RWX 检测器
- [ ] 2.4 shellcode 两写法 ｜ [ ] 2.5 内存映射文件 ｜ [ ] 2.6 堆喷射(P)

### 模块 3
- [ ] 3.1 ADS ｜ [ ] 3.2 时间戳 ｜ [ ] 3.3 目录监控
- [ ] 3.4 持久化枚举 ｜ [ ] 3.5 重定向实验 ｜ [ ] 3.6 文件锁

### 模块 4
- [ ] 4.1 命名管道 C2 ｜ [ ] 4.2 单实例锁 ｜ [ ] 4.3 剪贴板
- [ ] 4.4 WM_COPYDATA ｜ [ ] 4.5 共享内存 + 事件

### 模块 5（双倍预算）
- [ ] 5.1 LoadLibrary 注入 ｜ [ ] 5.2 DLL 劫持 ｜ [ ] 5.3 全局钩子
- [ ] 5.4 Hollowing ｜ [ ] 5.5 手动映射（a__ b__ c__ d__）
- [ ] 5.6 反射加载 ｜ [ ] 5.7 注入检测器 ｜ [ ] 5.8 WOW64 一致性

### 模块 6
- [ ] 6.1 IAT Hook ｜ [ ] 6.2 Inline Hook ｜ [ ] 6.3 Hook 检测器 ｜ [ ] 6.4 Detours

### 模块 7
- [ ] 7.1 迷你调试器 ｜ [ ] 7.2 反调试 10 种 ｜ [ ] 7.3 绕过 ｜ [ ] 7.4 VEH

### 模块 8
- [ ] 8.1 服务 ｜ [ ] 8.2 提权 ｜ [ ] 8.3 令牌复制 ｜ [ ] 8.4 完整性检查 ｜ [ ] 8.5 服务路径劫持

### 模块 9（可选）
- [ ] 9.1 TCP ｜ [ ] 9.5 连接枚举 ｜ [ ] 9.2 / 9.3 / 9.4（可选）

### 模块 10
- [ ] 10.1 注入检测器 v2（建议必做） ｜ [ ] 10.2 / 10.3 / 10.4 / 10.5（选 1–2 个）

### 贯穿项
- [ ] `target/target.exe` 靶进程完成
- [ ] `detect/` 下至少 8 条规则
- [ ] 每个项目有 `README.md` 三行记录
