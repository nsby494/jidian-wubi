# FreeWB 只读字典索引格式（.fwi v1）

设计目标：让 `wbzx.mb` / `pinyin.mb` 在运行时**零解析、零堆分配、跨会话共享**，通过 `mmap(MAP_PRIVATE)` 只读映射，由内核页缓存按需调页。

## 文件布局（小端序）

| 区域 | 偏移 | 长度 | 说明 |
|---|---|---|---|
| Header | 0 | 40 B | 10 个 `uint32_t`（见下表） |
| Code Offset Array | `offsetsOffset` | `(recordCount + 1) × 4` | `offsets[i]` 为第 i 条记录的 `code\0hz\0` 起始偏移（相对文件起点） |
| String Pool | `poolOffset` | `poolSize` | 连续存放 `code\0hz\0`，与 `.mb` 中记录顺序一致（按 code 字典序） |
| Single-Char Bitset | `singleBitsOffset` | `(recordCount + 7) / 8` | bit i = 1 表示第 i 条 `hz` 为单个 UTF-8 字符（用于单字/词组判别） |
| Metadata | `metaOffset` | `metaSize` | `uint32_t metaLen` + 文本元数据（表名/描述/通配符等），预留扩展 |

### Header 字段

| 字段 | 偏移 | 值 |
|---|---|---|
| `magic` | 0 | `0x31494646`（ASCII `FWI1`） |
| `version` | 4 | `1` |
| `flags` | 8 | bit0 = 按 code 有序；bit1 = 无重复 code 校验通过（保留） |
| `recordCount` | 12 | 记录数 N |
| `offsetsOffset` | 16 | 40 |
| `poolOffset` | 20 | `40 + (N + 1) × 4` |
| `poolSize` | 24 | 字符串池字节数 |
| `singleBitsOffset` | 28 | 4 字节对齐后的 pool 末尾 |
| `metaOffset` | 32 | bitset 末尾（4 字节对齐） |
| `metaSize` | 36 | 元数据块字节数（含 `metaLen` 自身） |

## 查询语义

- 取第 i 条记录：`const char *p = base + offsets[i];` → `code = {p, strlen(p)}`；`hz = {p + code.size() + 1, strlen(...)}`。
- 前缀查询：`lower_bound` 在 `[0, N)` 上对 `code(i)` 二分，随后顺序扫描直到 `code(i)` 不再以 `prefix` 开头；返回 `std::string_view` 借用映射内存，全程无堆分配。
- 单字/词组判别：读取 `singleBitsOffset` 对应 bit，无需构建 `unordered_map`。

## 与现有 `.mb` 的兼容性

`tools/mb2index` 可离线解析现有 `.mb`（header 7 个长度前缀字段 + inputCode + wildChar + bRule + 3 组 rules + 变长记录），逐条转换并校验；运行时 Linux 路径仍可使用 `MbDictionaryTable`，macOS 路径使用 `MmapDictionary`，两者候选输出须通过 1000 组前缀对比测试保持一致。
