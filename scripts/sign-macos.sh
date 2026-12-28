#!/usr/bin/env bash
# 签名与公证 FreeWB.app / FreeWB-*.pkg
# 用法: CODESIGN_IDENTITY="Developer ID Application: ..." scripts/sign-macos.sh [app|pkg|notarize|all]
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
APP_DIR="${ROOT_DIR}/FreeWB.app"
PKG_FILE="${ROOT_DIR}/dist/FreeWB-4.0.0.pkg"
ACTION="${1:-all}"

[[ "$(uname -s)" == "Darwin" ]] || { echo "sign-macos.sh 需要 macOS" >&2; exit 1; }

sign_app() {
    : "${CODESIGN_IDENTITY:?请设置 CODESIGN_IDENTITY（Developer ID Application 证书）}"
    [[ -d "${APP_DIR}" ]] || { echo "缺少 ${APP_DIR}" >&2; exit 1; }
    # 先签嵌套组件（Framework 内 dylib 与 helper app），再签主程序与 bundle。
    find "${APP_DIR}" -type f \( -name '*.dylib' -o -name '*.so' \) | while IFS= read -r lib; do
        codesign --force --options runtime --timestamp --sign "${CODESIGN_IDENTITY}" "${lib}"
    done
    if [[ -d "${APP_DIR}/Contents/Resources/FreeWBPreferences.app" ]]; then
        codesign --force --deep --options runtime --timestamp --sign "${CODESIGN_IDENTITY}" \
            "${APP_DIR}/Contents/Resources/FreeWBPreferences.app"
    fi
    find "${APP_DIR}" -name '*.app' -maxdepth 4 | while IFS= read -r helper; do
        [[ "${helper}" == "${APP_DIR}" ]] && continue
        codesign --force --options runtime --timestamp --sign "${CODESIGN_IDENTITY}" "${helper}"
    done
    codesign --force --options runtime --timestamp --sign "${CODESIGN_IDENTITY}" "${APP_DIR}"
    codesign --verify --deep --strict --verbose=2 "${APP_DIR}"
    echo "已签名并校验 ${APP_DIR}"
}

sign_pkg() {
    : "${DEVELOPER_ID_INSTALLER:?请设置 DEVELOPER_ID_INSTALLER（Developer ID Installer 证书）}"
    [[ -f "${PKG_FILE}" ]] || { echo "缺少 ${PKG_FILE}" >&2; exit 1; }
    productsign --sign "${DEVELOPER_ID_INSTALLER}" "${PKG_FILE}" "${PKG_FILE}.signed"
    mv "${PKG_FILE}.signed" "${PKG_FILE}"
    pkgutil --check-signature "${PKG_FILE}"
}

notarize() {
    : "${NOTARY_PROFILE:?请设置 NOTARY_PROFILE（xcrun notarytool store-credentials 创建的 profile）}"
    local target="${1:-${PKG_FILE}}"
    ditto -c -k --keepParent "${APP_DIR}" "${ROOT_DIR}/dist/FreeWB.zip"
    xcrun notarytool submit "${ROOT_DIR}/dist/FreeWB.zip" --keychain-profile "${NOTARY_PROFILE}" --wait
    xcrun stapler staple "${APP_DIR}"
    if [[ -f "${target}" ]]; then
        xcrun notarytool submit "${target}" --keychain-profile "${NOTARY_PROFILE}" --wait
        xcrun stapler staple "${target}"
    fi
    spctl -a -vv --type exec "${APP_DIR}" || true
    echo "公证与装订完成"
}

case "${ACTION}" in
    app)      sign_app ;;
    pkg)      sign_pkg ;;
    notarize) notarize ;;
    all)      sign_app; sign_pkg; notarize ;;
    *)        echo "用法: $0 [app|pkg|notarize|all]" >&2; exit 2 ;;
esac
