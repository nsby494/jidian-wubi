#!/usr/bin/env bash
# 组装 FreeWB.app bundle（cmake --install 到 Contents，随后生成图标与修复签名前置条件）
set -euo pipefail

BUILD_DIR="${1:?用法: make-bundle.sh <build_dir> <install_contents_prefix> <arch>}"
CONTENTS_DIR="${2:?缺少 Contents 安装前缀}"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
mkdir -p "${CONTENTS_DIR}"
APP_DIR="$(cd "${CONTENTS_DIR}/.." && pwd)"

echo "== 组装 ${APP_DIR} =="
cmake --install "${BUILD_DIR}" --prefix "${CONTENTS_DIR}"


# 将非系统 dylib（如 Homebrew 的 opencc、marisa）复制进 Contents/Frameworks 并改为 @rpath，
# 避免产出的 .app/.pkg 依赖构建机上的 /opt/homebrew 路径。
bundle_third_party_dylibs() {
    local target="$1"
    local deps dep base dir
    deps=$(otool -L "${target}" | awk 'NR>1 {print $1}')
    while IFS= read -r dep; do
        [[ -z "${dep}" ]] && continue
        case "${dep}" in
            /System/*|/usr/lib/*|@loader_path/*|@executable_path/*) continue ;;
            @rpath/*)
                base="${dep#@rpath/}"
                for dir in /opt/homebrew/lib /opt/homebrew/opt/*/lib /usr/local/lib /usr/local/opt/*/lib; do
                    if [[ -f "${dir}/${base}" ]]; then dep="${dir}/${base}"; break; fi
                done
                [[ -f "${dep}" ]] || continue
                ;;
            *) ;;
        esac
        base="$(basename "${dep}")"
        if [[ ! -f "${FRAMEWORKS_DIR}/${base}" ]]; then
            cp "${dep}" "${FRAMEWORKS_DIR}/${base}"
            chmod u+w "${FRAMEWORKS_DIR}/${base}"
            install_name_tool -id "@rpath/${base}" "${FRAMEWORKS_DIR}/${base}"
            bundle_third_party_dylibs "${FRAMEWORKS_DIR}/${base}"
        fi
        install_name_tool -change "${dep}" "@rpath/${base}" "${target}" 2>/dev/null || true
    done <<< "${deps}"
}

FRAMEWORKS_DIR="${CONTENTS_DIR}/Frameworks"
for bin in "${CONTENTS_DIR}/MacOS/FreeWB" "${FRAMEWORKS_DIR}"/*.dylib; do
    [[ -f "${bin}" ]] || continue
    bundle_third_party_dylibs "${bin}"
done

# Info.plist 引用 freewb.icns；若尚未提供 icns，则从 SVG 生成（macOS sips + iconutil）。
ICNS="${CONTENTS_DIR}/Resources/freewb.icns"
PNG="${ROOT_DIR}/resources/icon/freewb.png"
SVG="${ROOT_DIR}/resources/icon/freewb.svg"
if [[ ! -f "${ICNS}" ]]; then
    # 若没有 PNG，用 macOS Quick Look 把 SVG 渲染为 512px PNG（仅在 macOS 可用）。
    if [[ ! -f "${PNG}" && -f "${SVG}" ]] && command -v qlmanage >/dev/null; then
        QL_DIR="$(mktemp -d)"
        qlmanage -t -s 512 -o "${QL_DIR}" "${SVG}" >/dev/null 2>&1 || true
        if [[ -f "${QL_DIR}/freewb.svg.png" ]]; then
            PNG="${QL_DIR}/freewb.svg.png"
        fi
    fi
    if [[ -f "${PNG}" ]] && command -v sips >/dev/null && command -v iconutil >/dev/null; then
        ICONSET="$(mktemp -d)/freewb.iconset"
        mkdir -p "${ICONSET}"
        for sz in 16 32 128 256 512; do
            sips -z "${sz}" "${sz}" "${PNG}" --out "${ICONSET}/icon_${sz}x${sz}.png" >/dev/null
            dbl=$((sz * 2))
            sips -z "${dbl}" "${dbl}" "${PNG}" --out "${ICONSET}/icon_${sz}x${sz}@2x.png" >/dev/null
        done
        iconutil -c icns "${ICONSET}" -o "${ICNS}"
        echo "  已生成 ${ICNS}"
    elif [[ -f "${SVG}" ]]; then
        cp "${SVG}" "${CONTENTS_DIR}/Resources/freewb.svg"
        echo "  提示: 未找到 freewb.png，图标暂用 SVG；如需菜单栏图标请在 macOS 上补充 .icns"
    fi
fi

echo "== Bundle 完成: ${APP_DIR} =="
find "${APP_DIR}" -maxdepth 3 -type f | sort | sed 's|.*/FreeWB.app/|FreeWB.app/|'
