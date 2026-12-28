# macOS 兼容性与性能 QA 清单（Step 4.3）

> 当前执行环境为 Linux aarch64，无法运行 macOS/IMK；以下项目需在 macOS 机器/runner 上逐项勾选并归档结果。
> 性能指标采集命令见 `docs/perf.md`。

## 1. 安装与生命周期

- [ ] 全新用户执行 `FreeWB-4.0.0.pkg` 安装成功，`/Library/Input Methods/FreeWB.app` 存在
- [ ] 系统设置 → 键盘 → 输入法 中可见并添加「极点五笔」（简体/繁体两个模式）
- [ ] 选中后可实际打字；切换输入法/切回无残留预编辑
- [ ] 首次启动自动创建 `~/Library/Application Support/FreeWB/data` 并复制码表
- [ ] 覆盖升级不丢 `user_word.txt`、`config.ini`、`autophrase.mb`
- [ ] 卸载（或移除 bundle）后用户数据仍保留
- [ ] `spctl -a -vv --type exec FreeWB.app` 通过；`stapler validate FreeWB.app` 通过

## 2. 输入功能

- [ ] 五笔单字、词组、简码输入；候选翻页与数字选字
- [ ] 拼音单字、词组输入；五笔拼音混输
- [ ] 智能造词、删词、调频（重启后生效）
- [ ] 中英文切换键（左/右 Shift、Control、Caps）按下生效（含 IMK 无 KeyUp 的补偿路径）
- [ ] 简繁转换开关、标点中/英、全/半角切换
- [ ] 字典查询（若启用）与用户词库导入导出
- [ ] 设置工具改配置后，输入法热重载生效（`org.openkylin.freewb.configChanged`）
- [ ] Command+C/V/X/Z/A 等系统快捷键不被拦截
- [ ] Option/Alt 组合键按 macOS 语义放行

## 3. 宿主应用

| 应用 | 基本输入 | 候选窗口定位 | 预编辑 | 备注 |
|---|---|---|---|---|
| TextEdit | [ ] | [ ] | [ ] | |
| Safari | [ ] | [ ] | [ ] | |
| Mail | [ ] | [ ] | [ ] | |
| Notes | [ ] | [ ] | [ ] | |
| VS Code | [ ] | [ ] | [ ] | Electron |
| Chrome | [ ] | [ ] | [ ] | |
| Microsoft Word | [ ] | [ ] | [ ] | |
| 密码框（安全输入） | [ ] | N/A | N/A | 应原样透传，不应崩溃 |

## 4. 系统环境

- [ ] Apple Silicon (arm64) 与 Intel (x86_64)（或 universal）
- [ ] macOS 12 / 13 / 14 / 15（按支持的版本矩阵）
- [ ] 多显示器、不同 DPI/缩放
- [ ] 键盘布局：US / ABC / 中文拼音
- [ ] 休眠唤醒、快速切换输入源、多用户会话
- [ ] 空闲 10 分钟 CPU ≈ 0%、内存无增长

## 5. 性能门禁（P2）

- [ ] `vmmap --summary <pid>` 常驻内存 < 20 MB
- [ ] Instruments System Trace：按键路径无 fork/exec
- [ ] `os_signpost`：按键到上屏 P50/P99 记录并达到 P99 < 5 ms
- [ ] Instruments Allocations：连续输入时无持续内存增长
