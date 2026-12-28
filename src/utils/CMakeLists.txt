message(STATUS "building utils module")

include_directories("${CMAKE_SOURCE_DIR}/include")
add_library(${PROJECT_NAME}-utils SHARED
    ConvertUTF.c
    settings.cpp
    key.cpp
    utils.cpp
    sound.cpp
    log.cpp
    sqlite3.c
    vklayouts.cpp
)

target_include_directories(${PROJECT_NAME}-utils PUBLIC ${CMAKE_SOURCE_DIR}/src/utils)

if ("${OS_TYPE}" STREQUAL "Darwin")
    # 仓库自带的 libspdlog.a 为 Linux ELF；macOS 直接使用内置 header-only spdlog。
    target_include_directories(${PROJECT_NAME}-utils PUBLIC ${PROJECT_SOURCE_DIR}/include)
    target_compile_definitions(${PROJECT_NAME}-utils PUBLIC SPDLOG_COMPILED_LIB=0)
    target_link_libraries(${PROJECT_NAME}-utils PUBLIC "-framework AudioToolbox" "-framework CoreFoundation")
else()
    target_link_libraries(${PROJECT_NAME}-utils PUBLIC ${PROJECT_SOURCE_DIR}/libs/${CMAKE_SYSTEM_NAME}/${ARCH_TYPE}/libspdlog.a)
endif()

find_package(Threads REQUIRED)
if (THREADS_FOUND)
    target_link_libraries(${PROJECT_NAME}-utils PRIVATE Threads::Threads ${CMAKE_DL_LIBS})
endif()


install(TARGETS ${PROJECT_NAME}-utils LIBRARY DESTINATION ${FREEWB_INSTALL_LIBDIR})
