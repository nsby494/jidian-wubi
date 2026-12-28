# macOS 移植进度（Step 0.1 – 4.4）

分支：`macos-port`（基于 `upstream` commit `c426e11`）

## 已完成

| Step | 状态 | 提交内容 |
|---|---|---|
| 0.1 分支与骨架 | ✅ | `scripts/build-macos.sh`、目录约定、docs |
| 0.2 CMake Darwin 适配 | ✅ | Darwin 检测、bundle 路径、spdlog header-only、opencc dylib 查找、无 D-Bus `NullDBusProxy` |
| 0.3 单测基线 | ✅（Linux） | 无 CMake 测试脚本；上游 2 项 KNOWN-FAIL 已记录 |
| 1.1 `.fwi` 索引格式 + mb2index | ✅ | 44.3 万条字典逐条校验一致；1.33 MB + 6.16 MB |
| 1.2 MmapDictionary | ✅ | 1003 组前缀与 MbDictionaryTable 完全一致 |
| 1.3 共享引擎 + OpenCC 懒加载 | ✅ | `SharedEngineCore`、`WbzxEngine/PyEngine` 共享字典构造、`loadHeaderFromFile` |
| 2.1 IMK `.app` 骨架 | ✅（代码） | Info.plist、main.mm、bundle 脚本 |
| 2.2 Carbon 键位映射 | ✅（Linux 单测） | `CarbonKeyMap` + 单测通过；中英切换键按下补偿 |
| 2.3 Controller + IDBus 桥接 | ✅（代码） | `FreeWBIMKController`、`MacIMKBridge` |
| 2.4 零卡顿热路径 | ✅（代码） | SoundID 预加载、日志裁剪、候选签名 diff |
| 3.1 用户词库 | ✅ | 有序 map 前缀查询、原子写 |
| 3.2 设置工具 | ✅（代码） | `FreeWBPreferences.app`、配置热重载通知 |
| 3.3 按需加载审计 | ✅ | `docs/macos-feature-loading.md` |
| 4.1 打包 | ✅（脚本） | `make-pkg.sh`、安装前后脚本 |
| 4.2 签名公证 | ✅（脚本） | `scripts/sign-macos.sh` |
| 4.3 QA 清单 | ✅（文档） | `docs/qa-macos.md`，待 macOS 实测打勾 |
| 4.4 文档与 CI | ✅ | README macOS 章节、LICENSES、macOS workflow |

## 验证状态

- **Linux aarch64（当前环境）**：核心库编译、`mb2index` 校验、MmapDictionary 一致性、Carbon 键位映射、以及 8 项单测通过；2 项上游既有 KNOWN-FAIL（`key_test`、`engine_py_test`）。
- **macOS 实测待办**：CMake 配置/编译、IMK `.app` 安装与打字、候选窗与预编辑、性能/内存门禁（需 macOS 机器或 CI runner）。

## 已知风险

见 `docs/risks.md`（R-01 ~ R-10），重点为 OpenCC 版本 ABI、IMKCandidates 运行时行为、以及需在 macOS 实测的性能门禁。
