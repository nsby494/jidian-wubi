# macOS 性能与内存基线记录

测量命令（macOS）：
- `vmmap --summary <FreeWB PID>`
- Xcode Instruments: Allocations / System Trace / Energy Log
- `os_signpost`: `handleEvent:client:` → `insertText:`

| 阶段 / Step | 常驻内存 (MB) | 字典脏内存 (MB) | 按键 P50 / P99 (ms) | fork/exec 次数 | 备注 |
|---|---|---|---|---|---|
| 基线（待 macOS 实测） | - | - | - | - | P0 完成后填入 |
