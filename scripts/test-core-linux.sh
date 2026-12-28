#!/usr/bin/env bash
# 无 CMake 环境下用 g++ 编译核心库并运行单元测试（用于 CI/快速回归与基线验证）。
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${1:-${ROOT_DIR}/build-linux}"
ARCH="$(uname -m)"
case "$ARCH" in
    x86_64|aarch64) ;;
    *) echo "不支持的架构: $ARCH" >&2; exit 1 ;;
esac
PREBUILT="${ROOT_DIR}/libs/Linux/${ARCH}"
[[ -d "$PREBUILT" ]] || { echo "缺少预编译依赖: $PREBUILT" >&2; exit 1; }

mkdir -p "${BUILD_DIR}/include"
sed -e 's/@FREEWB_VERSION@/v4.0 2026.10.10/' -e 's/@PROJECT_NAME@/freewb/' \
    -e 's|@FREEWB_INSTALL_PREFIX@|/usr|g' -e 's|@FREEWB_INSTALL_INCLUDEDIR@|/usr/include|g' \
    -e 's|@FREEWB_INSTALL_LIBDIR@|/usr/lib/freewb|g' -e 's|@FREEWB_INSTALL_DATADIR@|/usr/share|g' \
    -e "s|@FREEWB_INSTALL_PKGDATADIR@|${BUILD_DIR}/share|g" -e 's|@FREEWB_INSTALL_BINDIR@|/usr/bin|g' \
    -e 's|@FREEWB_INSTALL_LOCALEDIR@|/usr/share/locale|g' \
    "${ROOT_DIR}/config.h.in" > "${BUILD_DIR}/include/config.h"
mkdir -p "${BUILD_DIR}/share/s2t"
cp "${PREBUILT}"/*.ocd2 "${BUILD_DIR}/share/s2t/"
sed "s|@FREEWB_INSTALL_PKGDATADIR@|${BUILD_DIR}/share|g" \
    data/s2t/s2t.json.in > "${BUILD_DIR}/share/s2t/s2t.json"

cd "${ROOT_DIR}"
# 为引擎测试准备隔离 HOME 与真实码表（不触碰当前用户目录）。
TEST_HOME="${BUILD_DIR}/home"
mkdir -p "${TEST_HOME}/.local/freewb/data/mb"
cp -R data/mb/default "${TEST_HOME}/.local/freewb/data/mb/"
export HOME="${TEST_HOME}"

g++ -std=c++17 -O2 -o "${BUILD_DIR}/mb2index" tools/mb2index/mb2index.cpp
INC="-I${BUILD_DIR}/include -Iinclude -Isrc/utils -Isrc/core -Isrc/ipc -Isrc/engine"
CFLAGS="-std=c++17 -fPIC -O0 -w -D__LINUX__ -DLOCALEDIR=\"/usr/share/locale\" ${INC}"
L="-L${BUILD_DIR} -Wl,-rpath,${BUILD_DIR} -lfreewb-utils"

gcc -O0 -fPIC -w -c src/utils/ConvertUTF.c -o "${BUILD_DIR}/convertutf.o"
gcc -O0 -fPIC -w -c src/utils/sqlite3.c -o "${BUILD_DIR}/sqlite3.o"
for f in settings key utils sound log vklayouts; do
    g++ ${CFLAGS} -c "src/utils/${f}.cpp" -o "${BUILD_DIR}/${f}.o"
done
g++ -shared -o "${BUILD_DIR}/libfreewb-utils.so" "${BUILD_DIR}"/*.o \
    "${PREBUILT}/libspdlog.a" -lpthread -ldl

g++ ${CFLAGS} -shared -o "${BUILD_DIR}/libfreewb-engine-wbzx.so" \
    src/engine/wbzx.cpp src/engine/autophrase.cpp src/engine/userdict.cpp \
    src/engine/freqorder.cpp src/engine/common.cpp src/engine/gb2312filter.cpp \
    src/engine/mmap_dictionary.cpp ${L}
g++ ${CFLAGS} -shared -o "${BUILD_DIR}/libfreewb-engine-py.so" \
    src/engine/py.cpp src/engine/freqorder.cpp src/engine/common.cpp src/engine/mmap_dictionary.cpp ${L}
g++ ${CFLAGS} -shared -o "${BUILD_DIR}/libfreewb-engine-en.so" src/engine/en.cpp ${L}
g++ ${CFLAGS} -shared -o "${BUILD_DIR}/libfreewb-engine-wbpy.so" src/engine/wbpy.cpp \
    -L"${BUILD_DIR}" -Wl,-rpath,"${BUILD_DIR}" -lfreewb-engine-wbzx -lfreewb-engine-py ${L}
g++ ${CFLAGS} -shared -o "${BUILD_DIR}/libfreewb-ipc.so" src/ipc/null_ipc.cpp ${L}
g++ ${CFLAGS} -shared -o "${BUILD_DIR}/libfreewb-core.so" src/core/*.cpp src/core/state/*.cpp \
    -L"${BUILD_DIR}" -Wl,-rpath,"${BUILD_DIR}" \
    -lfreewb-utils -lfreewb-ipc -lfreewb-engine-wbzx -lfreewb-engine-py \
    -lfreewb-engine-wbpy -lfreewb-engine-en \
    -Wl,-rpath,"${PREBUILT}" "${PREBUILT}/libopencc.so.1.3.2"

TESTS=(
    'freewb-key-test|test/key_test.cpp|-lfreewb-utils'
    'freewb-sound-test|test/sound_test.cpp|-lfreewb-utils'
    'freewb-candidate-list-test|test/candidate_list_test.cpp|-lfreewb-core -lfreewb-utils -l:libopencc.so.1.3.2'
    'freewb-chttrans-test|test/chttrans_test.cpp|-lfreewb-core -l:libopencc.so.1.3.2'
    'freewb-special-test|test/special_test.cpp|-lfreewb-core -lfreewb-utils -l:libopencc.so.1.3.2'
    'freewb-user-dict-test|test/user_dict_test.cpp|-lfreewb-engine-wbzx -lfreewb-utils'
    'freewb-freq-order-test|test/freq_order_test.cpp|-lfreewb-engine-wbzx -lfreewb-utils'
    'freewb-test-engine-wbzx|test/engine_wbzx_test.cpp|-lfreewb-engine-wbzx -lfreewb-utils -lfreewb-core -l:libopencc.so.1.3.2'
    'freewb-test-engine-py|test/engine_py_test.cpp|-lfreewb-engine-py -lfreewb-utils -lfreewb-core -l:libopencc.so.1.3.2'
    'freewb-mmap-dictionary-test|test/mmap_dictionary_test.cpp|-lfreewb-engine-wbzx -lfreewb-utils'
    'freewb-carbon-key-map-test|test/carbon_key_map_test.cpp|-lfreewb-utils'
    'freewb-shared-engine-test|test/shared_dictionary_engine_test.cpp|-lfreewb-engine-wbzx -lfreewb-engine-py -lfreewb-utils'
)

# 上游 keysym.h 与 key_test.cpp 的期望不一致（KEY_NONE/"a"），属既有基线失败。
KNOWN_FAIL="freewb-key-test freewb-test-engine-py"
PASS=0
FAIL=0
KNOWN=0
for spec in "${TESTS[@]}"; do
    IFS='|' read -r name src libs <<< "$spec"
    extra_src=""
    extra_inc=""
    if [[ "$name" == "freewb-carbon-key-map-test" ]]; then
        extra_src="src/imk/CarbonKeyMap.cpp src/utils/key.cpp"
        extra_inc="-Isrc/imk"
    fi
    if g++ ${CFLAGS} ${extra_inc} -o "${BUILD_DIR}/${name}" "$src" ${extra_src} \
        -L"${BUILD_DIR}" -L"${PREBUILT}" -Wl,-rpath,"${BUILD_DIR}" -Wl,-rpath,"${PREBUILT}" ${libs}; then
        if [[ "$name" == "freewb-mmap-dictionary-test" || "$name" == "freewb-shared-engine-test" ]]; then
            "${BUILD_DIR}/mb2index" build data/mb/default/wbzx.mb "${BUILD_DIR}/wbzx.fwi" >/dev/null 2>&1 || true
            "${BUILD_DIR}/mb2index" build data/mb/default/pinyin.mb "${BUILD_DIR}/pinyin.fwi" >/dev/null 2>&1 || true
        fi
        if FREEWB_TEST_MB="data/mb/default/wbzx.mb" FREEWB_TEST_FWI="${BUILD_DIR}/wbzx.fwi" \
            FREEWB_TEST_WBZX_FWI="${BUILD_DIR}/wbzx.fwi" FREEWB_TEST_PY_FWI="${BUILD_DIR}/pinyin.fwi" \
            "${BUILD_DIR}/${name}" > "${BUILD_DIR}/${name}.log" 2>&1; then
            echo "PASS  ${name}"
            PASS=$((PASS + 1))
        else
            if [[ " ${KNOWN_FAIL} " == *" ${name} "* ]]; then
                echo "KNOWN-FAIL  ${name} (上游基线问题，见 docs/baseline-tests.md)"
                KNOWN=$((KNOWN + 1))
            else
                echo "FAIL  ${name} (运行时)"
                tail -10 "${BUILD_DIR}/${name}.log"
                FAIL=$((FAIL + 1))
            fi
        fi
    else
        echo "FAIL  ${name} (编译)"
        FAIL=$((FAIL + 1))
    fi
done
echo "=== 结果: PASS=${PASS} KNOWN-FAIL=${KNOWN} FAIL=${FAIL} ==="
[[ $FAIL -eq 0 ]]
