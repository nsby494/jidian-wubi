# macOS 按需加载与常驻内存审计（Step 3.3）

## 默认常驻（IME 进程）

| 资源 | 加载时机 | 常驻形态 |
|---|---|---|
| 五笔主码表 | 构建期生成 `wbzx.fwi`；运行时 `mmap` 只读映射 | 共享页缓存，脏内存≈0 |
| 拼音主码表 | 同上 `pinyin.fwi` | 共享页缓存，脏内存≈0 |
| 码表头/造词规则 | `MbDictionaryTable::loadHeaderFromFile()` 读取约 1 KB | 堆上很小 |
| 用户词库 | `UserDict::reload()` 读取 `user_word.txt`（有序 map） | 与用户词量成正比 |
| 自动词组 | `AutoPhrase::reloadDictionary()` 读取 `autophrase.mb`（用户数据，通常很小） | 与用户词组量成正比 |
| 音效 | 首次 `Sound::play` 且开关打开时预建 6 个 `SystemSoundID` | 约 40 KB |
| 日志 | 仅控制台 sink；Release 编译期 `SPDLOG_ACTIVE_LEVEL=SPDLOG_LEVEL_WARN` | 无文件句柄、无磁盘 flush |

## 不随 IME 常驻

| 资源 | 原因 / 加载时机 |
|---|---|
| OpenCC 简繁词库（`STPhrases.ocd2` 928 KB + `STCharacters.ocd2` 45 KB） | `Chttrans` 惰性加载：首次启用简繁并真正转换时才构造 `SimpleConverter` |
| 字典查询 SQLite（`freeime_chinese_dict.db` 7.5 MB） | IME 进程不打开；仅在独立的字典查询 UI（P3 后续）中按需打开，关闭即释放 |
| 37 套皮肤 / QSS / 图标 | 一期不移植 Linux Qt Panel，IME 只使用系统候选窗与菜单图标 |
| Qt 运行时 | IME 不链接 Qt；`FreeWBPreferences.app` 为独立进程，不常驻 |
| spdlog 静态库 | macOS 使用 header-only，Release 编译期裁剪 DEBUG |
| `.mb` 全量解析堆（原 ~90 MB/实例） | 已被 `.fwi` mmap 取代；仅 Linux 路径保留 `MbDictionaryTable::loadFromStream` |

## 验证方法（macOS）

- `vmmap --summary <FreeWB pid>`：确认 `.fwi` 映射以 Shared 页为主、Dirty 极小；
- `lsof -p <pid>`：确认未打开 `freeime_chinese_dict.db`、`*.ocd2`（除非启用简繁转换）；
- 修改 `~/Library/Application Support/FreeWB/enable_debug.txt` 可临时开启 DEBUG 日志排查。
