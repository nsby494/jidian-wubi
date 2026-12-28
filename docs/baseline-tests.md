# 核心单元测试基线（Step 0.3）

执行方式（无需 CMake）：`./scripts/test-core-linux.sh`
执行环境：Linux aarch64, GCC 12, 使用仓库自带 `libs/Linux/aarch64/libspdlog.a` 与 `libopencc.so.1.3.2`。

## 结果

| 用例 | 状态 | 说明 |
|---|---|---|
| `freewb-key-test` | **KNOWN-FAIL（上游既有）** | 上游 `test/key_test.cpp` 期望 `keySymFromUniqueName("a") == FreewbKey_a`、`keySymToUniqueName(FreewbKey_None) == ""`，但基线 `src/utils/keysym.h` 实际为 `KEY_a`/`KEY_NONE`("NONE")。与 macOS 移植改动无关，保留原样以免改变上游行为。 |
| `freewb-sound-test` | PASS | |
| `freewb-candidate-list-test` | PASS | |
| `freewb-chttrans-test` | PASS | OpenCC 懒加载后仍通过（测试脚本需提供本地 `s2t.json` 与 `.ocd2`） |
| `freewb-special-test` | PASS | |
| `freewb-user-dict-test` | PASS | |
| `freewb-freq-order-test` | PASS | |
| `freewb-test-engine-wbzx` | PASS | 共享 mmap 字典路径未改变默认行为 |
| `freewb-test-engine-py` | **KNOWN-FAIL（上游既有）** | 输入串 `nihaoaaoa` 过长，真实拼音码表无此前缀候选；同一引擎查询 `nihao` 可得到「你好」。与 macOS 改动无关 |
| `freewb-mmap-dictionary-test` | PASS | 1003 组前缀对比 `MbDictionaryTable`，wbzx 87,927 条 / pinyin 355,454 条逐条一致 |
| `freewb-carbon-key-map-test` | PASS | Carbon 键码/修饰键映射与 Command 放行 |
| `freewb-shared-engine-test` | PASS | 共享 mmap 字典下 WbzxEngine/PyEngine 输出与传统 `.mb` 路径一致 |
| `mb2index verify`（CMake/CTest 路径） | PASS | wbzx / pinyin 逐条比对 0 差异 |

最终一次全量本地运行：`PASS=10 KNOWN-FAIL=2 FAIL=0`。

## 字典索引校验数据

| 词库 | 记录数 | 原 .mb 大小 | .fwi 大小 | 有效载荷 |
|---|---|---|---|---|
| `wbzx.mb` | 87,927 | 1.82 MB | 1.33 MB | 1.03 MB |
| `pinyin.mb` | 355,454 | 8.20 MB | 6.16 MB | 5.00 MB |
| 合计 | 443,381 | 10.02 MB | 7.49 MB | 6.03 MB |

`.fwi` 运行时由 `mmap(MAP_PRIVATE)` 只读映射，查询路径零堆分配、跨会话共享。
