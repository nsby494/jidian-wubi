# 离线字典索引编译器：.mb -> .fwi（构建期工具，可在任意平台运行）
add_executable(mb2index mb2index.cpp)
set_target_properties(mb2index PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tools")

set(FREEWB_WBZX_FWI "${CMAKE_BINARY_DIR}/wbzx.fwi")
set(FREEWB_PY_FWI "${CMAKE_BINARY_DIR}/pinyin.fwi")
add_custom_command(
    OUTPUT "${FREEWB_WBZX_FWI}"
    COMMAND mb2index build "${PROJECT_SOURCE_DIR}/data/mb/default/wbzx.mb" "${FREEWB_WBZX_FWI}"
    DEPENDS mb2index "${PROJECT_SOURCE_DIR}/data/mb/default/wbzx.mb"
    COMMENT "Compiling wbzx.mb -> wbzx.fwi"
    VERBATIM
)
add_custom_command(
    OUTPUT "${FREEWB_PY_FWI}"
    COMMAND mb2index build "${PROJECT_SOURCE_DIR}/data/mb/default/pinyin.mb" "${FREEWB_PY_FWI}"
    DEPENDS mb2index "${PROJECT_SOURCE_DIR}/data/mb/default/pinyin.mb"
    COMMENT "Compiling pinyin.mb -> pinyin.fwi"
    VERBATIM
)
add_custom_target(freewb-dict-index ALL DEPENDS "${FREEWB_WBZX_FWI}" "${FREEWB_PY_FWI}")

if (ENABLE_TEST)
    add_test(NAME mb2index-verify-wbzx
             COMMAND mb2index verify "${PROJECT_SOURCE_DIR}/data/mb/default/wbzx.mb" "${FREEWB_WBZX_FWI}")
    add_test(NAME mb2index-verify-pinyin
             COMMAND mb2index verify "${PROJECT_SOURCE_DIR}/data/mb/default/pinyin.mb" "${FREEWB_PY_FWI}")
endif()
