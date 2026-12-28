#!/usr/bin/env bash
# 生成 FreeWB 安装包（.pkg）。需先在 macOS 上完成 FreeWB.app 组装。
# 用法: packaging/macos/make-pkg.sh <build_dir> <install_prefix>
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/../.." && pwd)"
APP_DIR="${ROOT_DIR}/FreeWB.app"
VERSION="4.0.0"
OUT_DIR="${ROOT_DIR}/dist"
PKG_ID="org.openkylin.freewb"
INSTALL_LOC="/Library/Input Methods"

[[ "$(uname -s)" == "Darwin" ]] || { echo "make-pkg.sh 需要 macOS" >&2; exit 1; }
[[ -d "${APP_DIR}" ]] || { echo "缺少 ${APP_DIR}，请先执行 scripts/build-macos.sh bundle" >&2; exit 1; }

STAGING="$(mktemp -d)"
trap 'rm -rf "${STAGING}"' EXIT
mkdir -p "${STAGING}/FreeWB.app" "${OUT_DIR}"
cp -R "${APP_DIR}/." "${STAGING}/FreeWB.app/"

COMPONENT_PKG="${STAGING}/FreeWB-component.pkg"
pkgbuild \
    --root "${STAGING}" \
    --identifier "${PKG_ID}" \
    --version "${VERSION}" \
    --install-location "${INSTALL_LOC}" \
    --scripts "${SCRIPT_DIR}/scripts" \
    "${COMPONENT_PKG}"

OUT_PKG="${OUT_DIR}/FreeWB-${VERSION}.pkg"
if [[ -n "${DEVELOPER_ID_INSTALLER:-}" ]]; then
    productbuild --package "${COMPONENT_PKG}" --sign "${DEVELOPER_ID_INSTALLER}" --output "${OUT_PKG}"
else
    productbuild --package "${COMPONENT_PKG}" --output "${OUT_PKG}"
    echo "提示: 未设置 DEVELOPER_ID_INSTALLER，产物未签名，无法通过 Gatekeeper。"
fi
echo "已生成 ${OUT_PKG}"
echo "安装后请在「系统设置 → 键盘 → 输入法」中添加「极点五笔」，必要时重新登录。"
