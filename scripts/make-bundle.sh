#!/usr/bin/env bash
# 组装 FreeWB.app bundle（cmake --install 到 Contents，随后生成图标与修复签名前置条件）
set -euo pipefail

BUILD_DIR="${1:?用法: make-bundle.sh <build_dir> <install_contents_prefix> <arch>}"
CONTENTS_DIR="${2:?缺少 Contents 安装前缀}"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
APP_DIR="$(cd "${CONTENTS_DIR}/.." && pwd)"

echo "== 组装 ${APP_DIR} =="
cmake --install "${BUILD_DIR}" --prefix "${CONTENTS_DIR}"

# Info.plist 引用 freewb.icns；若尚未提供 icns，则从 SVG 生成（macOS sips + iconutil）。
ICNS="${CONTENTS_DIR}/Resources/freewb.icns"
SVG="${ROOT_DIR}/resources/icon/freewb.svg"
if [[ ! -f "${ICNS}" && -f "${SVG}" ]] && command -v sips >/dev/null && command -v iconutil >/dev/null; then
    ICONSET="$(mktemp -d)/freewb.iconset"
    mkdir -p "${ICONSET}"
    for sz in 16 32 128 256 512; do
        sips -z "${sz}" "${sz}" "${SVG}" --out "${ICONSET}/icon_${sz}x${sz}.png" >/dev/null
        dbl=$((sz * 2))
        sips -z "${dbl}" "${dbl}" "${SVG}" --out "${ICONSET}/icon_${sz}x${sz}@2x.png" >/dev/null
    done
    iconutil -c icns "${ICONSET}" -o "${ICNS}"
    echo "  已生成 ${ICNS}"
fi

echo "== Bundle 完成: ${APP_DIR} =="
find "${APP_DIR}" -maxdepth 3 -type f | sort | sed 's|.*/FreeWB.app/|FreeWB.app/|'
