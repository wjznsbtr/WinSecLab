# 项目介绍
| 编号 | 小项目 | 要练的点 | 验收标准（客观判据） | 产出物 |
|---|---|---|---|---|
| 0.7 | **导入表遍历器** | `IMAGE_IMPORT_DESCRIPTOR`、`OriginalFirstThunk` vs `FirstThunk`、`IMAGE_THUNK_DATA`、按序号导入（`IMAGE_ORDINAL_FLAG`） | 打印每个 DLL 及其函数名；**能说清 `OriginalFirstThunk`（INT，磁盘上的名字表）与 `FirstThunk`（IAT，加载后被地址覆盖）在磁盘和内存中的差异**——这是 6.1 IAT Hook 的直接前提 | 同 0.5 |

# 源码
