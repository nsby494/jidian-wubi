message(STATUS "will build test cases")

# log.h pulls spdlog; prefer freewb bundled headers over system spdlog/fmt in /usr/include.
include_directories(BEFORE "${CMAKE_SOURCE_DIR}/include")

if (ENABLE_FCITX5)
    find_package(Fcitx5Utils REQUIRED)
    add_executable(freewb-sdbus-proxy-test sdbus_proxy_test.cpp)
    target_link_libraries(freewb-sdbus-proxy-test PRIVATE ${PROJECT_NAME}-ipc Fcitx5::Utils)
    add_test(NAME freewb-sdbus-proxy-test COMMAND freewb-sdbus-proxy-test)
endif()

add_executable(freewb-key-test key_test.cpp ${CMAKE_SOURCE_DIR}/src/utils/key.cpp)
target_include_directories(freewb-key-test PRIVATE ${CMAKE_SOURCE_DIR}/src/core)
target_link_libraries(freewb-key-test PRIVATE ${PROJECT_NAME}-utils)
add_test(NAME freewb-key-test COMMAND freewb-key-test)

if ("${OS_TYPE}" STREQUAL "Darwin")
    add_executable(freewb-carbon-key-map-test carbon_key_map_test.cpp
        ${CMAKE_SOURCE_DIR}/src/imk/CarbonKeyMap.cpp ${CMAKE_SOURCE_DIR}/src/utils/key.cpp)
    target_include_directories(freewb-carbon-key-map-test PRIVATE
        ${CMAKE_SOURCE_DIR}/src/core ${CMAKE_SOURCE_DIR}/src/imk)
    target_link_libraries(freewb-carbon-key-map-test PRIVATE ${PROJECT_NAME}-utils)
    add_test(NAME freewb-carbon-key-map-test COMMAND freewb-carbon-key-map-test)
endif()

add_executable(freewb-sound-test sound_test.cpp)
target_include_directories(freewb-sound-test PRIVATE ${CMAKE_SOURCE_DIR}/src/utils)
target_link_libraries(freewb-sound-test PRIVATE ${PROJECT_NAME}-utils)
add_test(NAME freewb-sound-test COMMAND freewb-sound-test)

add_executable(freewb-candidate-list-test candidate_list_test.cpp)
target_include_directories(freewb-candidate-list-test PRIVATE ${CMAKE_SOURCE_DIR}/src/core ${CMAKE_SOURCE_DIR}/src/utils)
target_link_libraries(freewb-candidate-list-test PRIVATE ${PROJECT_NAME}-core ${PROJECT_NAME}-utils)
add_test(NAME freewb-candidate-list-test COMMAND freewb-candidate-list-test)

add_executable(freewb-chttrans-test chttrans_test.cpp)
target_include_directories(freewb-chttrans-test PRIVATE ${CMAKE_SOURCE_DIR}/src/core)
target_link_libraries(freewb-chttrans-test PRIVATE ${PROJECT_NAME}-core)
add_test(NAME freewb-chttrans-test COMMAND freewb-chttrans-test)

add_executable(freewb-special-test special_test.cpp)
target_include_directories(freewb-special-test PRIVATE ${CMAKE_SOURCE_DIR}/src/core)
target_link_libraries(freewb-special-test PRIVATE ${PROJECT_NAME}-core ${PROJECT_NAME}-utils)
add_test(NAME freewb-special-test COMMAND freewb-special-test)

add_executable(freewb-test-engine-wbzx engine_wbzx_test.cpp)
target_include_directories(freewb-test-engine-wbzx PRIVATE ${CMAKE_SOURCE_DIR}/src/core ${CMAKE_SOURCE_DIR}/src/utils ${CMAKE_SOURCE_DIR}/src/engine)
target_link_libraries(freewb-test-engine-wbzx PRIVATE ${PROJECT_NAME}-engine-wbzx ${PROJECT_NAME}-utils ${PROJECT_NAME}-core)

add_executable(freewb-test-engine-py engine_py_test.cpp)
target_include_directories(freewb-test-engine-py PRIVATE ${CMAKE_SOURCE_DIR}/src/core ${CMAKE_SOURCE_DIR}/src/utils ${CMAKE_SOURCE_DIR}/src/engine)
target_link_libraries(freewb-test-engine-py PRIVATE ${PROJECT_NAME}-engine-py ${PROJECT_NAME}-utils ${PROJECT_NAME}-core)

add_executable(freewb-user-dict-test user_dict_test.cpp)
target_include_directories(freewb-user-dict-test PRIVATE ${CMAKE_SOURCE_DIR}/src/engine ${CMAKE_SOURCE_DIR}/src/utils)
target_link_libraries(freewb-user-dict-test PRIVATE ${PROJECT_NAME}-engine-wbzx ${PROJECT_NAME}-utils)
add_test(NAME freewb-user-dict-test COMMAND freewb-user-dict-test)

add_executable(freewb-shared-engine-test shared_dictionary_engine_test.cpp)
target_include_directories(freewb-shared-engine-test PRIVATE
    ${CMAKE_SOURCE_DIR}/src/engine ${CMAKE_SOURCE_DIR}/src/utils)
target_link_libraries(freewb-shared-engine-test PRIVATE
    ${PROJECT_NAME}-engine-wbzx ${PROJECT_NAME}-engine-py ${PROJECT_NAME}-utils)
add_dependencies(freewb-shared-engine-test freewb-dict-index)
add_test(NAME freewb-shared-engine-test COMMAND freewb-shared-engine-test)
set_tests_properties(freewb-shared-engine-test PROPERTIES ENVIRONMENT
    "FREEWB_TEST_WBZX_FWI=${CMAKE_BINARY_DIR}/wbzx.fwi;FREEWB_TEST_PY_FWI=${CMAKE_BINARY_DIR}/pinyin.fwi")

add_executable(freewb-mmap-dictionary-test mmap_dictionary_test.cpp)
target_include_directories(freewb-mmap-dictionary-test PRIVATE ${CMAKE_SOURCE_DIR}/src/engine ${CMAKE_SOURCE_DIR}/src/utils)
target_link_libraries(freewb-mmap-dictionary-test PRIVATE ${PROJECT_NAME}-engine-wbzx ${PROJECT_NAME}-utils)
add_dependencies(freewb-mmap-dictionary-test freewb-dict-index)
add_test(NAME freewb-mmap-dictionary-test COMMAND freewb-mmap-dictionary-test)
set_tests_properties(freewb-mmap-dictionary-test PROPERTIES ENVIRONMENT
    "FREEWB_TEST_MB=${PROJECT_SOURCE_DIR}/data/mb/default/wbzx.mb;FREEWB_TEST_FWI=${CMAKE_BINARY_DIR}/wbzx.fwi")

add_executable(freewb-freq-order-test freq_order_test.cpp)
target_include_directories(freewb-freq-order-test PRIVATE ${CMAKE_SOURCE_DIR}/src/engine ${CMAKE_SOURCE_DIR}/src/utils)
target_link_libraries(freewb-freq-order-test PRIVATE ${PROJECT_NAME}-engine-wbzx ${PROJECT_NAME}-utils)
add_test(NAME freewb-freq-order-test COMMAND freewb-freq-order-test)



# 为所有 CTest 用例准备隔离 HOME、真实码表与 OpenCC 测试数据
set(FREEWB_TEST_HOME "${CMAKE_BINARY_DIR}/test-home")
file(MAKE_DIRECTORY "${FREEWB_TEST_HOME}/.local/freewb/data/mb/default")
file(COPY "${CMAKE_SOURCE_DIR}/data/mb/default/wbzx.mb" "${CMAKE_SOURCE_DIR}/data/mb/default/pinyin.mb"
     DESTINATION "${FREEWB_TEST_HOME}/.local/freewb/data/mb/default")
set(FREEWB_TEST_DATA "${CMAKE_BINARY_DIR}/test-data")
file(MAKE_DIRECTORY "${FREEWB_TEST_DATA}/s2t")
file(COPY "${CMAKE_SOURCE_DIR}/libs/Linux/x86_64/STPhrases.ocd2"
          "${CMAKE_SOURCE_DIR}/libs/Linux/x86_64/STCharacters.ocd2"
     DESTINATION "${FREEWB_TEST_DATA}/s2t")
file(READ "${CMAKE_SOURCE_DIR}/data/s2t/s2t.json.in" FREEWB_S2T_TEMPLATE)
string(REPLACE "@FREEWB_INSTALL_PKGDATADIR@" "${FREEWB_TEST_DATA}" FREEWB_S2T_JSON "${FREEWB_S2T_TEMPLATE}")
file(WRITE "${FREEWB_TEST_DATA}/s2t/s2t.json" "${FREEWB_S2T_JSON}")
get_directory_property(FREEWB_TEST_TARGETS TESTS)
if (FREEWB_TEST_TARGETS)
    set_property(TEST ${FREEWB_TEST_TARGETS} APPEND PROPERTY ENVIRONMENT
        "HOME=${FREEWB_TEST_HOME}"
        "FREEWB_S2T_PROFILE=${FREEWB_TEST_DATA}/s2t/s2t.json")
endif()
