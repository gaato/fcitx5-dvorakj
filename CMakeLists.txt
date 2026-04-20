cmake_minimum_required(VERSION 3.25)

project(fcitx5-layoutrewrite VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(GNUInstallDirs)
include(CTest)

find_package(tomlplusplus CONFIG REQUIRED)

find_package(Fcitx5Utils QUIET CONFIG)
find_package(Fcitx5Core QUIET CONFIG)
find_package(Fcitx5Config QUIET CONFIG)

if(Fcitx5Utils_FOUND)
    include("${Fcitx5Utils_DIR}/Fcitx5CompilerSettings.cmake")
    include("${Fcitx5Utils_DIR}/Fcitx5Macros.cmake")
endif()

set(LAYOUTREWRITE_SOURCE_PROFILE_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/data/profiles")
set(LAYOUTREWRITE_INSTALL_PROFILE_DIR
    "${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_DATADIR}/fcitx5/layoutrewrite/profiles")

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/config/build_config.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/build_config.h"
    @ONLY)

add_library(layoutrewrite_core
    src/core/sequential_engine.cpp
    src/import/native_importer.cpp
    src/import/dvorakj_importer.cpp
    src/profile/profile_repository.cpp
    src/profile/profile_resolver.cpp)

target_include_directories(layoutrewrite_core
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_BINARY_DIR}/generated")

target_link_libraries(layoutrewrite_core
    PUBLIC
        tomlplusplus::tomlplusplus)

set_target_properties(layoutrewrite_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(BUILD_TESTING)
    add_executable(layoutrewrite_core_tests
        tests/core/sequential_engine_test.cpp)
    target_link_libraries(layoutrewrite_core_tests PRIVATE layoutrewrite_core)
    add_test(NAME layoutrewrite_core_tests COMMAND layoutrewrite_core_tests)

    add_executable(layoutrewrite_import_tests
        tests/import/dvorakj_importer_test.cpp)
    target_link_libraries(layoutrewrite_import_tests PRIVATE layoutrewrite_core)
    target_compile_definitions(layoutrewrite_import_tests PRIVATE
        LAYOUTREWRITE_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME layoutrewrite_import_tests COMMAND layoutrewrite_import_tests)

    add_executable(layoutrewrite_profile_tests
        tests/profile/profile_resolver_test.cpp)
    target_link_libraries(layoutrewrite_profile_tests PRIVATE layoutrewrite_core)
    add_test(NAME layoutrewrite_profile_tests COMMAND layoutrewrite_profile_tests)
endif()

if(Fcitx5Core_FOUND AND Fcitx5Config_FOUND AND Fcitx5Utils_FOUND)
    add_fcitx5_addon(layoutrewrite
        src/fcitx/addon.cpp
        src/fcitx/context_state.cpp
        src/fcitx/key_tokenizer.cpp
        src/fcitx/key_replayer.cpp
        src/fcitx/toggle_action.cpp)

    target_include_directories(layoutrewrite
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
            "${CMAKE_CURRENT_BINARY_DIR}/generated")

    target_link_libraries(layoutrewrite
        PRIVATE
            layoutrewrite_core
            Fcitx5::Core
            Fcitx5::Config
            Fcitx5::Utils)

    install(TARGETS layoutrewrite
            DESTINATION "${CMAKE_INSTALL_LIBDIR}/fcitx5")
    install(FILES src/layoutrewrite.conf
            DESTINATION "${CMAKE_INSTALL_DATADIR}/fcitx5/addon")
    install(FILES data/profiles/dvorakjp.toml data/profiles/direct-basic.toml
            DESTINATION "${CMAKE_INSTALL_DATADIR}/fcitx5/layoutrewrite/profiles")
else()
    message(WARNING
        "Fcitx5 development packages were not found via CMake. "
        "The core/import/profile libraries and tests will build, "
        "but the fcitx5 addon target is disabled.")
endif()
