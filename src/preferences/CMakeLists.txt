# macOS 设置工具（Cocoa，仅编辑 config.ini）
enable_language(OBJCXX)
set(CMAKE_OBJCXX_STANDARD 17)

configure_file(Info.plist.in "${CMAKE_CURRENT_BINARY_DIR}/Info.plist" @ONLY)

add_executable(FreeWBPreferences MACOSX_BUNDLE
    main.mm
    PreferencesController.h
    PreferencesController.mm
)

target_include_directories(FreeWBPreferences PRIVATE
    ${PROJECT_SOURCE_DIR}/src/utils
    ${PROJECT_SOURCE_DIR}/include
)
target_compile_options(FreeWBPreferences PRIVATE "-fobjc-arc")
target_link_libraries(FreeWBPreferences PRIVATE "-framework Cocoa" ${PROJECT_NAME}-utils)

set_target_properties(FreeWBPreferences PROPERTIES
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_BINARY_DIR}/Info.plist"
)

install(TARGETS FreeWBPreferences BUNDLE DESTINATION "${CMAKE_INSTALL_PREFIX}/Resources")
