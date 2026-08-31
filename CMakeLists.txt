cmake_minimum_required(VERSION 3.15)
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
    )
endif()

# Windowsの場合、必要なDLLを実行ファイルの隣に自動コピーする
if(WIN32)
    # rogue.exe 用のDLLコピー
    add_custom_command(TARGET rogue POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_RUNTIME_DLLS:rogue> "$<TARGET_FILE_DIR:rogue>"
        COMMAND_EXPAND_LISTS
    )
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
