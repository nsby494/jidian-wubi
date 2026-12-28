# FreeWB 适配 macOS 分步实施计划

> 前置文档：[适配分析](</vol1/1000/DeepSeak-Harness/devecocode/FreeWB-macOS-适配分析.md>) · [低内存高性能方案](</vol1/1000/DeepSeak-Harness/devecocode/FreeWB-macOS-低内存高性能方案.md>)
> 基线：`freewb-src/`（Gitee `openkylin/freewb` `upstream`，v4.0 2026.10.10，commit `c426e11`）
> 工作假设：在 `freewb-src` 上新建 `macos-port` 分支进行增量开发，上游 Linux 代码路径保持可用；新增代码集中在 `src/imk/`、`src/engine/mmap*`、`tools/mb2index/`、`packaging/macos/`、`scripts/`，对现有文件的改动控制在最小必要范围。

---

## 总览：阶段与门禁

| 阶段 | 目标 | 关键门禁 | 预计工期 |
|---|---|---|---|
| **P0 基线可编译** | macOS 上编译核心库并跑通现有单测 | `ctest` 全绿 | 2 天 |
| **P1 低内存字典基座** | 44.3 万条字典 mmap 化 + 共享引擎 | 2 实例内存增量 < 100 KB | 4 天 |
| **P2 IMK 最小可用（MVP）** | 真正能在 macOS 打字，且内存/延迟达标 | 常驻 < 20 MB、按键 P99 < 5 ms | 6 天 |
| **P3 功能补齐** | 用户词库 WAL、设置工具、按需加载功能 | 功能关闭即不占内存 | 7 天 |
| **P4 打包签名与回归** | 可安装、可公证、可发布的 `.pkg` | 签名/公证/兼容性矩阵全绿 | 5 天 |

**依赖链**：`P0 → P1 → P2 → P3 → P4`；P1 与 P2 的「bundle 骨架」可并行起步，但 P2 的运行验收依赖 P1 完成。

---

## P0：基线与可编译性（2 天）

### Step 0.1 — 建立分支与开发约定
- **动作**：`git checkout -b macos-port`；记录基线 commit；创建 `docs/`、`scripts/`、`src/imk/`、`tools/mb2index/`、`packaging/macos/` 目录骨架；写 `scripts/build-macos.sh` 统一构建入口与 `docs/plan.md`。
- **产出**：分支 `macos-port`、目录结构、构建脚本。
- **验收**：`./scripts/build-macos.sh --help` 可执行；`git status` 干净基线。

### Step 0.2 — CMake Darwin 适配（不含 IMK）
- **动作**：
  - `CMakeLists.txt`：识别 `Darwin` → `OS_TYPE=Darwin`、`-D__APPLE__`、`ARCH_TYPE`（`arm64` / `x86_64`）；仅 Linux 时 `find_package(ECM)`、`--version-script`；新增 `option(ENABLE_IMK ... Off)`。
  - `config.h.in`：非 Linux 不 `#include <libintl.h>`，`_(x)` 回退宏；资源路径宏改为 bundle 相对路径（通过 `FREEWB_BUNDLE_RESOURCES`）。
  - `src/CMakeLists.txt`：RPATH 改 `@loader_path` / `@rpath`（仅 Darwin）。
  - `src/utils/CMakeLists.txt`：Darwin 下 spdlog 改 header-only（不链接 `libs/Darwin/.../libspdlog.a`）。
  - `src/core/CMakeLists.txt`：Darwin 下通过 `find_library(OpenCC)` 或 `pkg-config` 找 `libopencc.dylib`，不再拼 `libs/${CMAKE_SYSTEM_NAME}/${ARCH_TYPE}`。
- **产出**：修改后的 CMake 文件与 `cmake/Darwin.cmake`。
- **验收**：`cmake -S . -B build -DENABLE_TEST=On && cmake --build build` 在 macOS 上成功生成 `libfreewb-{core,engine-*,utils,tools}.dylib`。

### Step 0.3 — 核心单元测试基线
- **动作**：启用并修复 `test/CMakeLists.txt` 中在 Darwin 下需调整项（如不使用 Fcitx5 的 sdbus 测试）；运行 `ctest --output-on-failure`。
- **产出**：`docs/baseline-tests.md` 记录通过用例。
- **验收**：`key_test`、`candidate_list_test`、`chttrans_test`、`special_test`、`user_dict_test`、`freq_order_test`、`engine_wbzx_test`、`engine_py_test` 全绿；作为后续所有优化的行为回归网。

> **P0 门禁**：核心库在 macOS 编译通过 + 现有单测全绿。

---

## P1：低内存字典基座（4 天）

### Step 1.1 — 字典索引格式设计与离线编译器
- **动作**：
  - 写 `docs/dict-index-format.md`：定义 `.fwi`（FreeWB Index）格式——magic/version、记录数、code 偏移数组 `uint32[N+1]`（按 code 字典序）、连续 UTF-8 字符串池、单字/词组标记位图、元数据区（表名、编码集、wildChar、rules）。
  - 写 `tools/mb2index/mb2index.cpp`：复用现有 `.mb` 二进制解析逻辑（已实测：header 7 个长度前缀字段 + inputCode + wildChar + bRule + 3 组 rules + 记录区），输出 `wbzx.fwi`、`pinyin.fwi`。
  - 写 `tools/mb2index/verify.cpp`：逐条比对原 `.mb` 与 `.fwi` 的 code/hz 序列。
- **产出**：格式文档、编译器、校验器、生成的 `.fwi` 文件。
- **验收**：`wbzx.mb` 87,927 条、`pinyin.mb` 355,454 条逐条一致；产物总量约 10 MB；校验器 0 差异。

### Step 1.2 — `MmapDictionary` 只读视图
- **动作**：新增 `src/engine/mmap_dictionary.h/.cpp`：`mmap(MAP_PRIVATE)` 只读映射、`munmap` RAII、`string_view` 前缀查询（`lower_bound` 连续区间）、无堆分配；提供 `appendCandidatesForPrefixView(prefix, out)` 与 `singleCharLexicon` 查询的最小替代接口。新增 `test/mmap_dictionary_test.cpp` 用 1000 组前缀对比 `MbDictionaryTable` 输出。
- **产出**：`MmapDictionary` 类与单元测试。
- **验收**：1000 组前缀候选输出 100% 一致；按键路径 0 次 `malloc`（Instruments Allocations 验证）。

### Step 1.3 — 共享引擎上下文与懒加载
- **动作**：
  - 新增 `src/core/SharedEngineCore.h/.cpp`（进程级单例）：持有 `MmapDictionary` 与共享 `WbzxEngine`/`PyEngine` 的只读索引；`Freewb` 增加可选构造参数接收共享上下文（Linux 路径不变）。
  - `Chttrans::Chttrans` 改为惰性加载 OpenCC（首次 `simpToTrad` 且 `available_` 时构造 `SimpleConverter`）。
  - `Freewb` / `EngineManager` 支持"每会话轻量状态"复用。
- **产出**：共享上下文、`Chttrans` 懒加载、可选的 `Freewb` 构造重载。
- **验收**：单测构造 2 个 `Freewb` 实例，`vmmap` 显示第二个实例脏内存增量 < 100 KB；`P0` 单测仍全绿。

> **P1 门禁**：字典零堆化 + 共享引擎成立 + 全部行为回归通过。

---

## P2：IMK 最小可用 MVP（6 天）

### Step 2.1 — IMK `.app` 骨架
- **动作**：新增 `src/imk/CMakeLists.txt`（`add_executable(FreeWB MACOSX_BUNDLE ...)`）、`main.mm`（`[[IMKServer alloc] initWithName:... bundleIdentifier:...]` + `NSApplicationMain`）、`Info.plist.in`（`LSBackgroundOnly=1`、`InputMethodConnectionName`、`InputMethodServerControllerClass`、`InputMethodServerDelegateClass`、`ComponentInputModeDict` 含简体/繁体/英文模式、`TISInputSourceID`、`TISIntendedLanguage=zh-Hans`、图标键）、`FreeWB.entitlements`（一期不启用 App Sandbox）。
- **产出**：可安装的 `FreeWB.app` 骨架。
- **验收**：复制到 `~/Library/Input Methods/`，`TISCreateInputSourceList` 能枚举到；系统「设置 → 键盘 → 输入法」中可添加并选中，不崩溃。

### Step 2.2 — 键盘事件映射与中英切换适配
- **动作**：新增 `src/imk/CarbonKeyMap.h/.cpp`：Carbon `keyCode`（0x00–0x7F）+ `NSEventModifierFlags` → `FreewbKeySym` + `FreewbKeyState`，覆盖 A–Z、0–9、标点、方向键、功能键、小键盘、修饰键（`NSFlagsChanged`），放行 `Command` 组合；实现中英切换键的"按下即触发/释放态补偿"，绕开 IMK 不投递 `NSKeyUp` 的限制。新增 `test/carbon_key_map_test.cpp`。
- **产出**：映射表与单测。
- **验收**：单测覆盖全部常用键与修饰组合；实测中英切换键生效、Command+C/V 不被拦截。

### Step 2.3 — `FreeWBIMKController` 与 `MacIMKBridge`
- **动作**：
  - `FreeWBIMKController.mm`：`handleEvent:client:` → `processKeyPress`；`activateServer`/`deactivateServer`/`inputControllerWillClose`；`setValue:forTag:client:` 模式切换；CommitCallback → `client insertText:replacementRange:`；预编辑 → `setMarkedText:selectionRange:replacementRange:` + `updateComposition()`。
  - `MacIMKBridge.mm`：实现 `ipc::IDBus` 33 个纯虚函数——一期完整实现候选/预编辑/工具栏属性/模式切换/剪贴板（`NSPasteboard`）/打开设置；其余给安全空实现；数据目录首次部署（`~/Library/Application Support/FreeWB`，从 `Contents/Resources/data` 拷贝）。
  - 候选窗优先使用系统 `IMKCandidates`（`setSelectionKeys` 用虚拟键码）。
- **产出**：可实际打字的 IMK 输入法。
- **验收**：TextEdit 中五笔/拼音输入、选候选、翻页、退格、上屏、中英/简繁切换正常；`vmmap --summary` 常驻内存 < 20 MB；切换输入源与切回无残留预编辑。

### Step 2.4 — 按键路径零卡顿
- **动作**：
  - 音效：`AudioServicesCreateSystemSoundID` 启动时预建 6 个 SoundID，`Sound::play` 的 Darwin 分支调 `AudioServicesPlaySystemSound`；
  - 日志：Darwin 走 `os_log`，release 编译期关闭 debug；
  - `MacIMKBridge` 加 64-bit FNV-1a 内容签名 diff，未变化不刷新 UI；
  - `CandidateList` 改 `string_view` + 分页惰性求值（仅当前页 ~5 条）+ 简繁转换结果缓存。
- **产出**：低延迟按键链路。
- **验收**：Instruments System Trace 显示按键期间 0 fork/exec、主线程耗时 < 1 ms；`os_signpost` 按键到上屏 P99 < 5 ms；连续输入 10 分钟 RSS 无增长。

> **P2 门禁（MVP）**：能在 macOS 真实打字 + 常驻内存 < 20 MB + 按键 P99 < 5 ms。

---

## P3：用户词库与功能补齐（7 天）

### Step 3.1 — 用户词库有序索引 + WAL
- **动作**：`src/engine/userdict.cpp` 将 `unordered_map` + 全表扫描/排序改为有序 `std::map`（或压缩 Trie）+ `lower_bound` 前缀区间；落盘改 append-only 日志 + 后台低优先级压缩 + 原子 rename；兼容现有 `user_word.txt` 格式读取。
- **产出**：新版 `UserDict` 与压测单测。
- **验收**：`user_dict_test` 全绿；1000 条用户词前缀查询 < 0.1 ms；造词/删词后重启保留、掉电不损坏文件。

### Step 3.2 — 设置与词库管理工具
- **动作**：新建 `FreeWBPreferences.app`（Cocoa 或不含 X11/DBus 的轻量 Qt）：码表/词库导入导出、快捷键、简繁/标点/全半角、音效开关、用户目录迁移（从 `~/.local/freewb` 一次性导入）；与 IME 通过 XPC 或共享配置目录 + `NSFileCoordinator` 同步。对应 `IDBus` 的 settings 类方法。
- **产出**：独立设置 App + 迁移逻辑。
- **验收**：改设置后当前会话即时生效；用户词库从 Linux 迁移无丢失。

### Step 3.3 — 按需启用功能
- **动作**：字典查询（懒打开 7.5 MB `freeime_chinese_dict.db`，关闭即释放）；简繁转换（P1 已懒加载）；音效开关；皮肤与软键盘（二期，软键盘若做需评估辅助功能权限，默认不做）。
- **产出**：按需加载分支与开关。
- **验收**：功能关闭时对应数据/库不加载（用 `vmmap` / Instruments 确认无相关映射）。

> **P3 门禁**：用户词库热路径达标 + 设置可用 + 功能关闭零内存占用。

---

## P4：打包、签名、回归与发布（5 天）

### Step 4.1 — Bundle 与安装包
- **动作**：`packaging/macos/` 下写 `bundle.sh`（部署 dylib 到 `Contents/Frameworks`、资源到 `Contents/Resources`、修复 `@rpath`/`@loader_path`）、`distribution.xml`、`scripts/postinstall`（TIS 注册刷新、首次数据部署、提示注销重登）、`scripts/preuninstall`（保留用户词库）；`pkgbuild`/`productbuild` 生成 `.pkg`。
- **产出**：可安装的 `.pkg`。
- **验收**：全新用户安装后可在系统设置启用并打字；覆盖升级不丢用户词库；卸载后用户词库仍在。

### Step 4.2 — 签名与公证
- **动作**：`codesign --force --deep --options runtime --timestamp --sign "Developer ID Application: ..."` 签 `.app` 及所有嵌套 dylib；`pkgbuild --sign "Developer ID Installer: ..."`；`xcrun notarytool submit` + `xcrun stapler staple`。
- **产出**：签名公证脚本与发布产物。
- **验收**：`codesign --verify --deep --strict --verbose=2`、`spctl -a -vv`、`xcrun stapler validate` 全部通过。

### Step 4.3 — 兼容性与性能回归矩阵
- **动作**：按矩阵实测并归档结果到 `docs/qa-macos.md`：TextEdit / Safari / Mail / Notes / VS Code / Electron 应用 / Microsoft Office；密码框（安全输入）；多显示器与不同 DPI；US/ABC/中文键盘布局；休眠唤醒；快速切换输入法；macOS 版本矩阵；`vmmap` / Instruments / `os_signpost` 指标归档。
- **产出**：QA 报告与性能基线。
- **验收**：阻塞项清零，内存与延迟指标满足 P2 门禁。

### Step 4.4 — 文档与自动化
- **动作**：更新 `README.md` 的 macOS 章节；`docs/LICENSES.md` 汇总 MulanPSL-2.0 / Apache-2.0(OpenCC) / MIT(spdlog) / SQLite / SimpleIni / ConvertUTF；Gitee Go 或 GitHub Actions 增加 macOS 构建+单测+打包流水线；可选 Sparkle 自动更新。
- **产出**：文档、CI 配置、发布说明。
- **验收**：CI 在干净 macOS runner 上从零构建出通过测试的 `.pkg`。

---

## 执行约定

1. **一步一提交**：每个 Step 对应一次可独立编译/回滚的提交，提交信息用 `feat(macos): Step X.Y ...`。
2. **不破坏 Linux 路径**：所有 Darwin 改动以宏/CMake 条件隔离，现有 Fcitx4/Fcitx5/IBus 构建不受影响；P0 单测全程作为回归网。
3. **先量后改**：每个涉及性能的 Step 先记录 `vmmap` / Instruments 基线，改完复测并写入 `docs/perf.md`。
4. **验收优先**：未通过当前 Step 验收标准不进入下一 Step；遇阻先记录在 `docs/risks.md` 并给出替代方案。
5. **可交付物**：每一步的产出文件都落在 `freewb-src` 工作分支内，最终交付 `macos-port` 分支 + `.pkg` + 文档。

---

## 下一步

确认后从 **Step 0.1** 开始编写：建立 `macos-port` 分支与目录骨架，随后进入 Step 0.2 的 Darwin CMake 适配。
