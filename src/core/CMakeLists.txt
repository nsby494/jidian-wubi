message(STATUS "Building core module")

add_library(${PROJECT_NAME}-core SHARED
    freewb.cpp
    candidatelist.cpp
    enginemanager.cpp
    committer.cpp
    chttrans.cpp
    charwidth.cpp
    punc.cpp
    virtualkeyboard.cpp
    special.cpp
    sharedenginecore.cpp
    state/idle.cpp
    state/adduserphrase.cpp
    state/deleteuserphrase.cpp
    state/tempenglish.cpp
    state/temppinyin.cpp
    state/statemanager.cpp
)
target_include_directories(${PROJECT_NAME}-core PUBLIC
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/src/core
    ${CMAKE_SOURCE_DIR}/src/ipc
    ${CMAKE_SOURCE_DIR}/src/engine)
target_link_libraries(${PROJECT_NAME}-core PUBLIC ${PROJECT_NAME}-utils ${PROJECT_NAME}-ipc ${PROJECT_NAME}-engine-wbzx ${PROJECT_NAME}-engine-py ${PROJECT_NAME}-engine-wbpy ${PROJECT_NAME}-engine-en)

if ("${OS_TYPE}" STREQUAL "Darwin")
    find_path(FREEWB_OPENCC_INCLUDE_DIR NAMES opencc/SimpleConverter.hpp
              HINTS /opt/homebrew/include /usr/local/include)
    find_library(FREEWB_OPENCC_LIBRARY NAMES opencc
                 HINTS /opt/homebrew/lib /usr/local/lib)
    if (NOT FREEWB_OPENCC_LIBRARY)
        message(FATAL_ERROR "macOS 需要 libopencc.dylib；请先构建 opencc 1.3.2 或通过 -DFREEWB_OPENCC_LIBRARY= 指定路径")
    endif()
    # 优先使用与 libopencc.dylib 同版本的 Homebrew 头文件，避免仓库内置 1.3.2 头文件 ABI 不匹配。
    target_include_directories(${PROJECT_NAME}-core BEFORE PUBLIC ${FREEWB_OPENCC_INCLUDE_DIR})
    target_link_libraries(${PROJECT_NAME}-core PUBLIC ${FREEWB_OPENCC_LIBRARY})
    set(FREEWB_OPENCC_PREBUILT_DIR "${PROJECT_SOURCE_DIR}/libs/Linux/x86_64")
else()
    target_link_libraries(${PROJECT_NAME}-core PUBLIC ${PROJECT_SOURCE_DIR}/libs/${CMAKE_SYSTEM_NAME}/${ARCH_TYPE}/libopencc.so.1.3.2)
    set(FREEWB_OPENCC_PREBUILT_DIR "${PROJECT_SOURCE_DIR}/libs/${CMAKE_SYSTEM_NAME}/${ARCH_TYPE}")
endif()

install(TARGETS ${PROJECT_NAME}-core DESTINATION ${FREEWB_INSTALL_LIBDIR})

if (NOT "${OS_TYPE}" STREQUAL "Darwin")
    install(FILES ${FREEWB_OPENCC_PREBUILT_DIR}/libopencc.so DESTINATION ${FREEWB_INSTALL_LIBDIR})
    install(FILES ${FREEWB_OPENCC_PREBUILT_DIR}/libopencc.so.1.3 DESTINATION ${FREEWB_INSTALL_LIBDIR})
    install(FILES ${FREEWB_OPENCC_PREBUILT_DIR}/libopencc.so.1.3.2 DESTINATION ${FREEWB_INSTALL_LIBDIR})
endif()

# .ocd2 数据与 CPU 架构无关
install(FILES ${FREEWB_OPENCC_PREBUILT_DIR}/STPhrases.ocd2 DESTINATION ${FREEWB_INSTALL_PKGDATADIR}/s2t)
install(FILES ${FREEWB_OPENCC_PREBUILT_DIR}/STCharacters.ocd2 DESTINATION ${FREEWB_INSTALL_PKGDATADIR}/s2t)
