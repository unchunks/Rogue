cmake_minimum_required(VERSION 3.15)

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

    # 3Dモデルから 2D表示用の画像を作り直す道具（普段はビルドしない）
    add_executable(bake_sprites EXCLUDE_FROM_ALL "${CMAKE_CURRENT_SOURCE_DIR}/tools/bake_sprites.cpp")
    rogue_enable_warnings(bake_sprites)
    target_link_libraries(bake_sprites PRIVATE ${ROGUE_SDL2MAIN_TARGET} rogue_core)

    # 曲と効果音を合成して assets/music と assets/sound に書き出す道具（普段はビルドしない）
    find_path(ROGUE_VORBIS_INCLUDE_DIR vorbis/vorbisenc.h)
    find_library(ROGUE_VORBISENC_LIBRARY vorbisenc)
    find_library(ROGUE_VORBIS_LIBRARY vorbis)
    find_library(ROGUE_OGG_LIBRARY ogg)
    if(ROGUE_VORBIS_INCLUDE_DIR AND ROGUE_VORBISENC_LIBRARY AND ROGUE_VORBIS_LIBRARY AND ROGUE_OGG_LIBRARY)
        find_package(Threads REQUIRED)
        add_executable(bake_audio EXCLUDE_FROM_ALL
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/bake_audio.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/audio/Synth.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/audio/Score.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/audio/Songs.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/audio/Sounds.cpp"
        )
        rogue_enable_warnings(bake_audio)
        target_include_directories(bake_audio PRIVATE "${ROGUE_VORBIS_INCLUDE_DIR}")
        target_link_libraries(bake_audio PRIVATE
            "${ROGUE_VORBISENC_LIBRARY}" "${ROGUE_VORBIS_LIBRARY}" "${ROGUE_OGG_LIBRARY}" Threads::Threads)
    endif()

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

    # Windowsの場合、必要なDLLを実行ファイルの隣に自動コピーする
    if(WIN32)
        # rogue.exe 用のDLLコピー
        add_custom_command(TARGET rogue POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_RUNTIME_DLLS:rogue> "$<TARGET_FILE_DIR:rogue>"
            COMMAND_EXPAND_LISTS
        )
    endif()
endif()

# ---------------------------------------------------------------------------
# Tests
#
# These tests use the minimal SDL stubs in tests/include, so they can be built
# even on machines where the real SDL2 development libraries are not installed.
# ---------------------------------------------------------------------------
if(ROGUE_BUILD_TESTS)
    enable_testing()

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_AinB.cpp")
        add_executable(test_ainb
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_AinB.cpp"
        )
        rogue_enable_warnings(test_ainb)
        target_include_directories(test_ainb
            PRIVATE
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/include"
                "${CMAKE_CURRENT_SOURCE_DIR}/src"
                "${CMAKE_CURRENT_SOURCE_DIR}"
        )
        add_test(NAME test_ainb COMMAND test_ainb)
    endif()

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
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Partner.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Character.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Enemy.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Tile.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/LTexture.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Pathfinding/AStarFinder.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/AStar.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Party/PartnerAIController.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Systems/EnemyAIController.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Systems/TurnSystem.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Skills/Skill.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Skills/AbilitySystem.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Skills/SkillSystem.cpp"
    )
    rogue_enable_warnings(test_architecture)
    target_include_directories(test_architecture
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/include"
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
            "${CMAKE_CURRENT_SOURCE_DIR}"
    )
    add_test(NAME test_architecture COMMAND test_architecture)

    add_executable(test_meta
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_meta.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Meta/Profile.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Meta/SaveManager.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Meta/MissionBoard.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Meta/MetaSession.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Dungeon/Errand.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Items/ItemInventory.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Item.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/GenerateDungeon/Mission.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Player.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Partner.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Character.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Tile.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/LTexture.cpp"
    )
    rogue_enable_warnings(test_meta)
    target_include_directories(test_meta
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/include"
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
            "${CMAKE_CURRENT_SOURCE_DIR}"
    )
    add_test(NAME test_meta COMMAND test_meta)

    add_executable(test_gimmicks
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_gimmicks.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Dungeon/Trap.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Dungeon/TrapSystem.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Dungeon/LampOilSystem.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Dungeon/ShadowNest.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Dungeon/HiddenItemSystem.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Skills/AbilitySystem.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Player.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Partner.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Character.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Enemy.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/AStar.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Pathfinding/AStarFinder.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Tile.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/LTexture.cpp"
    )
    rogue_enable_warnings(test_gimmicks)
    target_include_directories(test_gimmicks
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/include"
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
            "${CMAKE_CURRENT_SOURCE_DIR}"
    )
    add_test(NAME test_gimmicks COMMAND test_gimmicks)

    add_executable(test_items
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_items.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Items/ItemInventory.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Items/ItemSystem.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Party/PartnerAIController.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Skills/AbilitySystem.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Skills/Skill.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Skills/SkillSystem.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Systems/TurnSystem.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Systems/EnemyAIController.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Pathfinding/AStarFinder.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/AStar.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Item.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/GenerateDungeon/Mission.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Meta/Profile.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Meta/SaveManager.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Meta/MissionBoard.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Meta/MetaSession.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Dungeon/Errand.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Player.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Partner.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Character.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Enemy.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Tile.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/LTexture.cpp"
    )
    rogue_enable_warnings(test_items)
    target_include_directories(test_items
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/include"
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
            "${CMAKE_CURRENT_SOURCE_DIR}"
    )
    add_test(NAME test_items COMMAND test_items)

    add_executable(test_party
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_party.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Party/PartnerAIController.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Party/RecruitmentSystem.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Dungeon/Trap.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Dungeon/TrapSystem.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Skills/AbilitySystem.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Skills/Skill.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Skills/SkillSystem.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Systems/TurnSystem.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Systems/EnemyAIController.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Pathfinding/AStarFinder.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/AStar.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Items/ItemInventory.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Item.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/GenerateDungeon/Mission.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Meta/Profile.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Meta/SaveManager.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Meta/MissionBoard.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Meta/MetaSession.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Dungeon/Errand.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Player.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Partner.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Character.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Enemy.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Tile.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/LTexture.cpp"
    )
    rogue_enable_warnings(test_party)
    target_include_directories(test_party
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/include"
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
            "${CMAKE_CURRENT_SOURCE_DIR}"
    )
    add_test(NAME test_party COMMAND test_party)

    add_executable(test_events
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_events.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Hall.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Generator.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/AreaDivide.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/RRA.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Dungeon/Errand.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Dungeon/GiftFlame.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Dungeon/NightMood.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Dungeon/WaySite.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Party/PartnerAIController.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Skills/AbilitySystem.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Skills/Skill.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Skills/SkillSystem.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Gameplay/Pathfinding/AStarFinder.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/AStar.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/GenerateDungeon/Mission.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Meta/MissionBoard.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Player.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Partner.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Character.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Enemy.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Tile.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/LTexture.cpp"
    )
    rogue_enable_warnings(test_events)
    target_include_directories(test_events
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/include"
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
            "${CMAKE_CURRENT_SOURCE_DIR}"
    )
    add_test(NAME test_events COMMAND test_events)

    add_custom_target(run_tests
        COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
        DEPENDS test_player test_architecture test_meta test_gimmicks test_items test_party test_events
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
# 
#     # テスト用の実行ファイルにもSDL2をリンクしてパスを教える
#     target_link_libraries(test_run PRIVATE
#         SDL2_image::SDL2_image
#         SDL2_ttf::SDL2_ttf
#         SDL2_mixer::SDL2_mixer
#         SDL2::SDL2
#     )
# 
#     # SDL2が勝手にGUIアプリにするのを防ぎ、コンソール用に戻す
#     if(WIN32 AND NOT MSVC)
#         target_link_options(test_run PRIVATE "-mconsole")
#     endif()
# 
#     # ターミナルから `cmake --build build --target run_test` でテストを実行可能に
#     add_custom_target(rogue_run_test
#         COMMAND test_run
#         DEPENDS test_run
#         WORKING_DIRECTORY "$<TARGET_FILE_DIR:test_run>"
#     )
# endif()
