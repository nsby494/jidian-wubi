set(CMAKE_BUILD_WITH_INSTALL_RPATH TRUE)
if ("${OS_TYPE}" STREQUAL "Darwin")
    set(CMAKE_INSTALL_RPATH "@loader_path;@loader_path/../Frameworks;@executable_path/../Frameworks")
else()
    set(CMAKE_INSTALL_RPATH "$ORIGIN;${FREEWB_INSTALL_LIBDIR};")
endif()

include_directories("${PROJECT_SOURCE_DIR}/include")

add_subdirectory(utils)
add_subdirectory(ipc)
add_subdirectory(engine)
add_subdirectory(core)
add_subdirectory(tools)

if ("${OS_TYPE}" STREQUAL "Linux")
    add_subdirectory(panel)
endif()

if("${OS_TYPE}" STREQUAL "Linux" AND ENABLE_FCITX4)
    add_subdirectory(fcitx4)
endif()

if("${OS_TYPE}" STREQUAL "Linux" AND ENABLE_FCITX5)
    add_subdirectory(fcitx5)
endif()

if("${OS_TYPE}" STREQUAL "Linux" AND ENABLE_IBUS)
    add_subdirectory(ibus)
endif()

if("${OS_TYPE}" STREQUAL "Darwin" AND ENABLE_IMK)
    add_subdirectory(imk)
    add_subdirectory(preferences)
endif()
