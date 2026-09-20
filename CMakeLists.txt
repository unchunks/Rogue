cmake_minimum_required(VERSION 3.15)
<<<<<<< HEAD
project(Rogue VERSION 1.0 LANGUAGES CXX)

# C++標準の設定
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# IDE (clangd / IntelliSense) 向けに compile_commands.json を生成
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS Debug Release RelWithDebInfo MinSizeRel)
endif()

# コンパイラごとのフラグ設定
if(MSVC)
    add_compile_options(/W3 /utf-8)
else()
    add_compile_options(-Wall -Wextra)
endif()

# =====================================================================
# 外部ライブラリの自動ダウンロードとビルド (FetchContent)
# =====================================================================
include(FetchContent)

# プロジェクト本体のみを利用し、システムへのインストールはスキップする
set(SDL2_DISABLE_INSTALL ON CACHE BOOL "" FORCE)

message(STATUS "Fetching SDL2...")
FetchContent_Declare(
    SDL2
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-2.32.10
)
FetchContent_MakeAvailable(SDL2)

# 拡張ライブラリが依存する外部ライブラリ(libpngやfreetype等)も
# 自動でダウンロード・ビルドさせるためのフラグ
set(SDL2IMAGE_VENDORED ON CACHE BOOL "" FORCE)
set(SDL2TTF_VENDORED ON CACHE BOOL "" FORCE)
set(SDL2MIXER_VENDORED ON CACHE BOOL "" FORCE)

# NASM等の特殊なコンパイラを要求する重いフォーマットを無効化
set(SDL2IMAGE_AVIF OFF CACHE BOOL "" FORCE)
set(SDL2IMAGE_JXL OFF CACHE BOOL "" FORCE)
set(SDL2IMAGE_WEBP OFF CACHE BOOL "" FORCE)
set(SDL2IMAGE_TIF OFF CACHE BOOL "" FORCE)

message(STATUS "Fetching SDL2_image...")
FetchContent_Declare(
    SDL2_image
    GIT_REPOSITORY https://github.com/libsdl-org/SDL_image.git
    GIT_TAG release-2.8.8
)
FetchContent_MakeAvailable(SDL2_image)

message(STATUS "Fetching SDL2_ttf...")
FetchContent_Declare(
    SDL2_ttf
    GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git
    GIT_TAG release-2.24.0
)
FetchContent_MakeAvailable(SDL2_ttf)

message(STATUS "Fetching SDL2_mixer...")
FetchContent_Declare(
    SDL2_mixer
    GIT_REPOSITORY https://github.com/libsdl-org/SDL_mixer.git
    GIT_TAG release-2.8.0
)
FetchContent_MakeAvailable(SDL2_mixer)
# =====================================================================

# ソースファイルの収集
file(GLOB_RECURSE SOURCES "src/*.cpp")

# メイン実行ファイルのターゲット
add_executable(rogue ${SOURCES})

# インクルードディレクトリの指定
target_include_directories(rogue PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

# ライブラリのリンク
# 順序が重要です（依存する側を上に、基礎となるSDL2を下に配置）
target_link_libraries(rogue PRIVATE
    SDL2_image::SDL2_image
    SDL2_ttf::SDL2_ttf
    SDL2_mixer::SDL2_mixer
    SDL2::SDL2main
    SDL2::SDL2
)

# 実行ファイルと同じ階層に assets フォルダを自動コピーする
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets")
    add_custom_command(TARGET rogue POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:rogue>/assets"
=======

project(RogueGame
    VERSION 1.0
    LANGUAGES CXX
)

# ---------------------------------------------------------------------------
# Project options
# ---------------------------------------------------------------------------
option(ROGUE_BUILD_GAME "Build the playable SDL2 game executable" ON)

include(CTest)
option(ROGUE_BUILD_TESTS "Build the lightweight unit tests" ${BUILD_TESTING})

option(ROGUE_COPY_ASSETS
    "Copy the assets directory next to the built game executable"
    ON
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---------------------------------------------------------------------------
# Helper functions
# ---------------------------------------------------------------------------
function(rogue_enable_warnings target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W3 /utf-8)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra)
    endif()
endfunction()

# Prefer SDL2 package config files (vcpkg/MSYS2 provide these), but fall back
# to pkg-config so Linux distributions and MSYS2 shells also work naturally.
function(rogue_find_config_or_pkg out_var package_name pkg_config_name)
    find_package(${package_name} CONFIG QUIET)

    if(${package_name}_FOUND)
        foreach(candidate ${ARGN})
            if(TARGET ${candidate})
                set(${out_var} ${candidate} PARENT_SCOPE)
                return()
            endif()
        endforeach()
    endif()

    find_package(PkgConfig REQUIRED)
    string(MAKE_C_IDENTIFIER "${package_name}" pkg_prefix)
    set(pkg_prefix "ROGUE_PKG_${pkg_prefix}")
    pkg_check_modules(${pkg_prefix} REQUIRED IMPORTED_TARGET ${pkg_config_name})
    set(${out_var} "PkgConfig::${pkg_prefix}" PARENT_SCOPE)
endfunction()

# ---------------------------------------------------------------------------
# Game target
# ---------------------------------------------------------------------------
if(ROGUE_BUILD_GAME)
    rogue_find_config_or_pkg(ROGUE_SDL2_TARGET
        SDL2
        sdl2
        SDL2::SDL2
        SDL2::SDL2-static
        SDL2::SDL2-shared
>>>>>>> unchunks/Rogueをポケダンに
    )
    rogue_find_config_or_pkg(ROGUE_SDL2_IMAGE_TARGET
        SDL2_image
        SDL2_image
        SDL2_image::SDL2_image
        SDL2_image::SDL2_image-static
        SDL2_image::SDL2_image-shared
    )
    rogue_find_config_or_pkg(ROGUE_SDL2_TTF_TARGET
        SDL2_ttf
        SDL2_ttf
        SDL2_ttf::SDL2_ttf
        SDL2_ttf::SDL2_ttf-static
        SDL2_ttf::SDL2_ttf-shared
    )
    rogue_find_config_or_pkg(ROGUE_SDL2_MIXER_TARGET
        SDL2_mixer
        SDL2_mixer
        SDL2_mixer::SDL2_mixer
        SDL2_mixer::SDL2_mixer-static
        SDL2_mixer::SDL2_mixer-shared
    )

    set(ROGUE_SDL_LIBRARIES
        ${ROGUE_SDL2_TARGET}
        ${ROGUE_SDL2_IMAGE_TARGET}
        ${ROGUE_SDL2_TTF_TARGET}
        ${ROGUE_SDL2_MIXER_TARGET}
    )

    # SDL2main is needed by some Windows toolchains, but is absent for others
    # and should remain optional.
    set(ROGUE_SDL2MAIN_TARGET "")
    if(TARGET SDL2::SDL2main)
        set(ROGUE_SDL2MAIN_TARGET SDL2::SDL2main)
    endif()

    file(GLOB_RECURSE ROGUE_CORE_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    )
    list(REMOVE_ITEM ROGUE_CORE_SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp"
    )

    add_library(rogue_core STATIC ${ROGUE_CORE_SOURCES})
    rogue_enable_warnings(rogue_core)
    target_include_directories(rogue_core
        PUBLIC
            "${CMAKE_CURRENT_SOURCE_DIR}"
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )
    target_link_libraries(rogue_core PUBLIC ${ROGUE_SDL_LIBRARIES})

    add_executable(rogue "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
    rogue_enable_warnings(rogue)
    target_link_libraries(rogue PRIVATE ${ROGUE_SDL2MAIN_TARGET} rogue_core)

    if(ROGUE_COPY_ASSETS AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets")
        add_custom_command(TARGET rogue POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/assets"
                "$<TARGET_FILE_DIR:rogue>/assets"
            COMMENT "Copying game assets"
            VERBATIM
        )
    endif()

    install(TARGETS rogue RUNTIME DESTINATION bin)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets")
        install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/"
            DESTINATION "share/rogue/assets"
        )
    endif()
endif()

<<<<<<< HEAD
# Windowsの場合、必要なDLLを実行ファイルの隣に自動コピーする
if(WIN32)
    # rogue.exe 用のDLLコピー
    add_custom_command(TARGET rogue POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_RUNTIME_DLLS:rogue> "$<TARGET_FILE_DIR:rogue>"
        COMMAND_EXPAND_LISTS
=======
# ---------------------------------------------------------------------------
# Tests
#
# These tests use the minimal SDL stubs in tests/include, so they can be built
# even on machines where the real SDL2 development libraries are not installed.
# ---------------------------------------------------------------------------
if(ROGUE_BUILD_TESTS)
    enable_testing()

    add_executable(test_ainb
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_AinB.cpp"
    )
    rogue_enable_warnings(test_ainb)
    target_include_directories(test_ainb
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/include"
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
            "${CMAKE_CURRENT_SOURCE_DIR}"
>>>>>>> unchunks/Rogueをポケダンに
    )
    add_test(NAME test_ainb COMMAND test_ainb)

    add_executable(test_player
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_Player.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Player.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Character.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Tile.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/LTexture.cpp"
    )
    rogue_enable_warnings(test_player)
    target_include_directories(test_player
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/include"
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
            "${CMAKE_CURRENT_SOURCE_DIR}"
    )
    add_test(NAME test_player COMMAND test_player)

    add_executable(test_architecture
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_architecture.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Player.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Character.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Enemy.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Tile.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/LTexture.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Pathfinding/AStarFinder.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/AStar.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Systems/EnemyAIController.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Systems/TurnSystem.cpp"
    )
    rogue_enable_warnings(test_architecture)
    target_include_directories(test_architecture
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/include"
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
            "${CMAKE_CURRENT_SOURCE_DIR}"
    )
    add_test(NAME test_architecture COMMAND test_architecture)

    add_custom_target(run_tests
        COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
        DEPENDS test_ainb test_player test_architecture
        USES_TERMINAL
    )


    # Backward-compatible convenience target matching the old Makefile name.
    add_custom_target(run_test DEPENDS run_tests)
endif()

# --- テスト用ターゲットのビルド ---
# if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_AinB.cpp")
#     add_executable(test_run tests/test_AinB.cpp)
#     target_include_directories(test_run PRIVATE
#         ${CMAKE_CURRENT_SOURCE_DIR}/tests/include
#         ${CMAKE_CURRENT_SOURCE_DIR}/src
#     )

#     # テスト用の実行ファイルにもSDL2をリンクしてパスを教える
#     target_link_libraries(test_run PRIVATE
#         SDL2_image::SDL2_image
#         SDL2_ttf::SDL2_ttf
#         SDL2_mixer::SDL2_mixer
#         SDL2::SDL2
#     )

#     # SDL2が勝手にGUIアプリにするのを防ぎ、コンソール用に戻す
#     if(WIN32 AND NOT MSVC)
#         target_link_options(test_run PRIVATE "-mconsole")
#     endif()

#     # ターミナルから `cmake --build build --target run_test` でテストを実行可能に
#     add_custom_target(rogue_run_test
#         COMMAND test_run
#         DEPENDS test_run
#         WORKING_DIRECTORY "$<TARGET_FILE_DIR:test_run>"
#     )
# endif()
