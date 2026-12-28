# 风险与决策记录

| 编号 | 风险 / 决策点 | 影响 | 应对 | 状态 |
|---|---|---|---|---|
| R-01 | macOS 输入法无法上架 Mac App Store，只能商店外分发 | 分发与更新方式 | `.pkg` + Developer ID + 公证 + Sparkle | 已确认，P4 处理 |
| R-02 | IMK 通常只投递 `NSKeyDown`，核心 `processKeyRelease` 的中英切换键判定依赖抬起事件 | 中英切换键失效 | Step 2.2 用按下即触发/释放态补偿 | 待实现 |
| R-03 | IMK 为每会话创建 Controller，默认每会话 `new Freewb` 会放大字典内存 | 内存随 App 数线性增长 | P1 共享 `MmapDictionary` + 薄 `SessionContext` | 待实现 |
| R-04 | 预编译 ELF 库（`libopencc.so`、`libspdlog.a`）不可用于 macOS | 编译失败 | spdlog header-only / `os_log`，opencc 编 dylib | Step 0.2 处理 |
| R-05 | 当前构建环境为 Linux aarch64 且缺少 CMake，无法实测 macOS 编译与 IMK 运行 | 验收受限 | 本地用 `g++ -fsyntax-only` / `bash -n` / 离线校验；macOS 构建与 QA 需在 macOS runner 执行 | 已知环境限制 |
| R-06 | 上游 `test/key_test.cpp` 与 `src/utils/keysym.h` 键名定义不一致（`KEY_a` vs `a`、`KEY_NONE` vs 空串） | 基线单测 1 项失败 | 记录为 KNOWN-FAIL，不修改上游键名表；macOS 键位映射使用 `FreewbKeySym` 枚举，不受影响 | 已确认（Step 0.3） |
| R-07 | 内置 `sqlite3.c` 为 3.6.17，64 位下存在 `SQLITE_PTR_TO_INT`/`SQLITE_INT_TO_PTR` 指针截断告警 | 字典查询 DB 在 64 位 macOS 上的潜在稳定性风险 | 一期 IME 不加载 7.5 MB 字典 DB；P3 若启用字典查询需升级至现代 SQLite 或改用系统 libsqlite3 | 待 P3 处理 |
