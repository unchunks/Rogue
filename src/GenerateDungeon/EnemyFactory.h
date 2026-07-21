#pragma once

#include <random>
#include <vector>

#include "Enemy.h"

extern std::mt19937 random_engine;
extern std::uniform_int_distribution<int> random_num;

// GoF Factory Method / Factory:
// Enemy の種類選択・スプライト設定・初期位置設定を一箇所に集約する。
// Dungeon は Enemy の組み立て手順を知らず、「敵を作る」ことだけを依頼する。
class EnemyFactory
{
public:
    static Enemy create(ENEMY_TYPE type, int id, const std::vector<std::vector<SDL_Rect>>& spriteClips, Ivec2 spawnPos)
    {
        Enemy enemy(type, id);
        enemy.sprile_clips = spriteClips.at(static_cast<int>(type));
        enemy.setDataPos(spawnPos);
        return enemy;
    }

    static Enemy createRandom(int id, const std::vector<std::vector<SDL_Rect>>& spriteClips, Ivec2 spawnPos)
    {
        const auto type = static_cast<ENEMY_TYPE>(random_num(random_engine) % static_cast<int>(ENEMY_TYPE_NUMBER));
        return create(type, id, spriteClips, spawnPos);
    }
};
