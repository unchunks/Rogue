#include <iostream>
#include <cassert>
#include <vector>
#include <string>
#include <stdarg.h>
#include <random>

#include "SDL2/SDL.h"
#include "GenerateDungeon/Player.h"
#include "GenerateDungeon/Character.h"

// Stubs for global/static variables needed by Character.cpp and Tile.cpp
SDL_Renderer* gRenderer = nullptr;
LTexture gTileTexture;
SDL_Rect gTileClips[TOTAL_TILE_SPRITES];
std::random_device rd;
std::mt19937 random_engine(rd());
std::uniform_int_distribution<int> random_num(0, 32767);



void test_player_reset() {
    std::cout << "Running test_player_reset..." << std::endl;

    // Initial setup: maxHP=100, STR=20, VIT=20
    Player p(10, 20, 100, 20, 20);

    // 1. Modify states to non-default values
    p.receiveDamage(50); // nowHP becomes 60 (100 - (50 - 20/2))
    assert(p.getNowHP() == 60);

    p.levelUp(100); // level becomes 2, exp becomes 0, maxHP += 10 (110), nowHP += 10 (70)
    assert(p.level == 2);
    assert(p.getMaxHP() == 110);
    assert(p.getNowHP() == 70);

    p.setDir(LEFT);
    p.setState(DEAD);

    // 2. Call reset
    p.reset();

    // 3. Verify reset states
    // nowHP should be reset to current maxHP
    assert(p.getNowHP() == p.getMaxHP());
    assert(p.getNowHP() == 110); // Note: current implementation doesn't reset maxHP to initial

    // mState should be ALIVE
    assert(p.getState() == ALIVE);

    // mDir should be DOWN
    assert(p.getDir() == DOWN);

    // level should be 1
    assert(p.level == 1);

    // exp should be 0
    assert(p.exp == 0);

    std::cout << "test_player_reset passed!" << std::endl;
}

// 4方向それぞれ、1歩で隣のマスの中央まで進むこと
void test_player_moves_in_four_directions() {
    std::cout << "Running test_player_moves_in_four_directions..." << std::endl;

    const DIRECTION dirs[] = {UP, DOWN, LEFT, RIGHT};
    const Ivec2 expected[] = {Ivec2(10, 9), Ivec2(10, 11), Ivec2(9, 10), Ivec2(11, 10)};
    for (int i = 0; i < 4; ++i) {
        Player p(0, 0, 100, 20, 20);
        p.setDataPos(Ivec2(10, 10));
        p.setDir(dirs[i]);

        int steps = 0;
        do {
            p.move({}, {});
            ++steps;
        } while (!p.onTileCenter() && steps < 100);

        assert(p.onTileCenter());
        assert(p.getDataPos() == expected[i]);
    }

    std::cout << "test_player_moves_in_four_directions passed!" << std::endl;
}

int main() {
    test_player_reset();
    test_player_moves_in_four_directions();
    std::cout << "All Player tests passed!" << std::endl;
    return 0;
}
