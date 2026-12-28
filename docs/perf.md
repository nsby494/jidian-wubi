# macOS 性能与内存基线记录

测量命令（macOS）：
- `vmmap --summary <FreeWB PID>`
- Xcode Instruments: Allocations / System Trace / Energy Log
- `os_signpost`: `handleEvent:client:` → `insertText:`

| 阶段 / Step | 常驻内存 (MB) | 字典脏内存 (MB) | 按键 P50 / P99 (ms) | fork/exec 次数 | 备注 |
|---|---|---|---|---|---|
| 基线（待 macOS 实测） | - | - | - | - | P0 完成后填入 |

## 静态测量（Linux aarch64 实现验证）

| 项 | 数值 |
|---|---|
| wbzx.fwi | 1.33 MB（87,927 条） |
| pinyin.fwi | 6.16 MB（355,454 条） |
| 原始 .mb 解析堆估算 | ~80–100 MB / Freewb 实例 |
| 共享 mmap 后每会话字典脏内存 | ≈ 0（共享页缓存） |
| `mb2index` 校验 | 443,381 条逐条一致 |
