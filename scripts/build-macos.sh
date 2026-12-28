#!/usr/bin/env bash
# FreeWB macOS 统一构建入口
# 用法见 --help。实际编译/打包需在 macOS 上执行；--check 可在任意平台做结构自检。
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build-macos"
INSTALL_PREFIX="${ROOT_DIR}/install-macos"
ARCH="$(uname -m)"
BUILD_TYPE="Release"
CMAKE_EXTRA=()
ACTION="all"

usage() {
    cat <<'EOF'
用法: scripts/build-macos.sh <action> [选项]

action:
  configure   仅运行 CMake 配置
  build       编译（自动先 configure）
  test        运行单元测试（ENABLE_TEST=On）
  bundle      生成 FreeWB.app
  pkg         生成安装包（P4 阶段实现）
  all         configure + build + test + bundle
  clean       删除 build-macos 与 install-macos
  check       仓库结构与脚本语法自检（任意平台可执行）
  help        显示本帮助

选项:
  -a, --arch ARCH       arm64 | x86_64 | universal (默认当前机器架构)
  -t, --type TYPE       Debug | Release (默认 Release)
  -p, --prefix PATH     CMake 安装前缀 (默认 ./install-macos)
  -B, --build-dir PATH  构建目录 (默认 ./build-macos)
  -D, --define ARG      额外传递给 CMake 的 -D 参数（可重复）
EOF
}

need_macos() {
    if [[ "$(uname -s)" != "Darwin" ]]; then
        echo "错误: $1 需要 macOS 环境（当前为 $(uname -s)）。可使用 --check 做结构自检。" >&2
        exit 1
    fi
}

while [[ $# -gt 0 ]]; do
    case "$1" in
        configure|build|test|bundle|pkg|all|clean|check|help)
            ACTION="$1"; shift ;;
        -a|--arch)
            ARCH="${2:?--arch 需要参数}"; shift 2 ;;
        -t|--type)
            BUILD_TYPE="${2:?--type 需要参数}"; shift 2 ;;
        -p|--prefix)
            INSTALL_PREFIX="${2:?--prefix 需要参数}"; shift 2 ;;
        -B|--build-dir)
            BUILD_DIR="${2:?--build-dir 需要参数}"; shift 2 ;;
        -D|--define)
            CMAKE_EXTRA+=("-D${2:?--define 需要参数}"); shift 2 ;;
        -h|--help)
            ACTION="help"; shift ;;
        --check)
            ACTION="check"; shift ;;
        *)
            echo "未知参数: $1" >&2; usage >&2; exit 2 ;;
    esac
done

cmake_arch_flag() {
    case "$ARCH" in
        arm64|aarch64)     echo "arm64" ;;
        x86_64|amd64)      echo "x86_64" ;;
        universal|both)    echo "arm64;x86_64" ;;
        *)                 echo "错误: 不支持的架构 $ARCH" >&2; return 1 ;;
    esac
}

do_configure() {
    need_macos "configure"
    local osx_arch
    osx_arch="$(cmake_arch_flag)"
    # 配置时即锁定 Contents 路径，确保 config.h 中的安装路径指向 bundle 内部。
    if [[ "${ACTION}" == "bundle" || "${ACTION}" == "pkg" || "${ACTION}" == "all" ]]; then
        INSTALL_PREFIX="${ROOT_DIR}/FreeWB.app/Contents"
    fi
    cmake -S "${ROOT_DIR}" -B "${BUILD_DIR}" \
        -G Ninja \
        -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
        -DCMAKE_OSX_ARCHITECTURES="${osx_arch}" \
        -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 \
        -DCMAKE_INSTALL_PREFIX="${INSTALL_PREFIX}" \
        -DENABLE_IMK=On \
        -DENABLE_TEST=On \
        ${CMAKE_EXTRA[@]+"${CMAKE_EXTRA[@]}"}
}

do_build() {
    need_macos "build"
    cmake --build "${BUILD_DIR}" --parallel "$(sysctl -n hw.ncpu)"
}

do_test() {
    need_macos "test"
    ctest --test-dir "${BUILD_DIR}" --output-on-failure
}

do_bundle() {
    need_macos "bundle"
    "${ROOT_DIR}/scripts/make-bundle.sh" "${BUILD_DIR}" "${INSTALL_PREFIX}" "${ARCH}"
}

do_check() {
    local ok=1
    echo "== FreeWB macOS 结构自检 =="
    for f in CMakeLists.txt config.h.in src/CMakeLists.txt src/core/freewb.h src/ipc/idbus.h \
             scripts/build-macos.sh docs/plan.md; do
        if [[ -f "${ROOT_DIR}/${f}" ]]; then
            echo "  OK   ${f}"
        else
            echo "  MISS ${f}"; ok=0
        fi
    done
    for d in src/imk tools/mb2index packaging/macos docs; do
        if [[ -d "${ROOT_DIR}/${d}" ]]; then
            echo "  OK   ${d}/"
        else
            echo "  MISS ${d}/"; ok=0
        fi
    done
    while IFS= read -r sh; do
        if bash -n "${sh}"; then
            echo "  OK   bash -n ${sh#${ROOT_DIR}/}"
        else
            echo "  FAIL bash -n ${sh#${ROOT_DIR}/}"; ok=0
        fi
    done < <(find "${ROOT_DIR}/scripts" "${ROOT_DIR}/packaging/macos" -name '*.sh' -type f 2>/dev/null)
    if command -v python3 >/dev/null && [[ -f "${ROOT_DIR}/src/imk/Info.plist.in" ]]; then
        if python3 -c 'import plistlib,sys; plistlib.loads(sys.stdin.read().encode())' < <(sed 's/@FREEWB_VERSION@/4.0.0/' "${ROOT_DIR}/src/imk/Info.plist.in"); then
            echo "  OK   Info.plist XML"
        else
            echo "  FAIL Info.plist XML"; ok=0
        fi
    fi
    [[ $ok -eq 1 ]] || { echo "结构自检未通过" >&2; exit 1; }
    echo "结构自检通过"
}

case "$ACTION" in
    help)      usage ;;
    check)     do_check ;;
    clean)     rm -rf "${BUILD_DIR}" "${INSTALL_PREFIX}"; echo "已清理" ;;
    configure) do_configure ;;
    build)     do_configure; do_build ;;
    test)      do_configure; do_build; do_test ;;
    bundle)    do_configure; do_build; do_bundle ;;
    pkg)       need_macos "pkg"; do_configure; do_build; do_bundle; "${ROOT_DIR}/packaging/macos/make-pkg.sh" "${BUILD_DIR}" "${INSTALL_PREFIX}" ;;
    all)       do_configure; do_build; do_test; do_bundle ;;
esac
