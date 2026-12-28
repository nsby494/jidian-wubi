# 第三方组件与许可证汇总

FreeWB 本体：MulanPSL-2.0（见仓库根 `LICENSE`）。随 macOS 应用分发的第三方组件如下：

| 组件 | 位置 | 许可证 | 说明 |
|---|---|---|---|
| OpenCC（词库/头文件） | `include/opencc`、`libs/*/ST*.ocd2`、运行时 `libopencc.dylib` | Apache-2.0 | 简繁转换；macOS 需自行构建/Homebrew 提供 dylib |
| spdlog | `include/spdlog`（macOS header-only） | MIT | 日志 |
| SQLite 3.6.17 | `src/utils/sqlite3.c` | Public Domain | 仅 Linux 面板/字典查询路径使用；macOS IME 不加载 |
| SimpleIni 4.25 | `src/utils/SimpleIni.h` | Public Domain（MIT 风格声明，见文件头） | 配置读写 |
| ConvertUTF | `src/utils/ConvertUTF.c` | Unicode, Inc. 许可声明 | UTF 转换 |
| keysym.h | `src/utils/keysym.h` | X11 键名定义派生 | 键位枚举 |
| Squirrel / IMK 实践参考 | 无代码拷贝 | — | 仅参考 Info.plist 结构与 IMK 用法 |

打包时应将本文件与 `LICENSE` 一并放入 `FreeWB.app/Contents/Resources/Licenses/`。
