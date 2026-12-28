# macOS InputMethodKit 输入法主体
enable_language(OBJCXX)
set(CMAKE_OBJCXX_STANDARD 17)

configure_file(Info.plist.in "${CMAKE_CURRENT_BINARY_DIR}/Info.plist" @ONLY)

add_executable(FreeWB
    main.mm
    FreeWBIMKController.h
    FreeWBIMKController.mm
    CarbonKeyMap.h
    CarbonKeyMap.cpp
)

target_compile_options(FreeWB PRIVATE "-fobjc-arc")
target_link_libraries(FreeWB PRIVATE
    "-framework InputMethodKit"
    "-framework Cocoa"
    "-framework AudioToolbox"
    ${PROJECT_NAME}-core
    ${PROJECT_NAME}-utils
    ${PROJECT_NAME}-ipc
    ${PROJECT_NAME}-engine-wbzx
    ${PROJECT_NAME}-engine-py
    ${PROJECT_NAME}-engine-wbpy
    ${PROJECT_NAME}-engine-en
)

# CMAKE_INSTALL_PREFIX 指向 FreeWB.app/Contents（由 scripts/make-bundle.sh 设置）
install(TARGETS FreeWB RUNTIME DESTINATION "${FREEWB_INSTALL_BINDIR}")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/Info.plist" DESTINATION "${CMAKE_INSTALL_PREFIX}")
install(FILES FreeWB.entitlements DESTINATION "${FREEWB_INSTALL_PKGDATADIR}")
