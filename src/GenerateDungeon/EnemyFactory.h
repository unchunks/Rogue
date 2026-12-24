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

    /// @brief その土地に現れる影の一覧。深くなるほど手ごわいものが混ざる
    static std::vector<ENEMY_TYPE> shadowsOf(REALM_TYPE _realm, int _depth)
    {
        struct Habitat
        {
            std::vector<ENEMY_TYPE> weak, mid, strong;
        };
        static const std::vector<Habitat> habitats = {
            {{DEKA, GROSSPIDER, KASA}, {YUMMY, MASKLING}, {SICKLE, CRYSTAL}},      // 木もれ日の森
            {{BALL, SOOT, GROSSPIDER}, {GURI, MASKLING, IRON}, {HUSK, GAZER}},      // 月影の遺跡
            {{JELYF, KASA, DEKA}, {WISP, YUMMY}, {GAZER, SICKLE}},                  // 霧灯りの湿原
            {{SOOT, BALL}, {TATSU, IRON}, {SCORPION, HUSK}},                        // 炎の炉心
            {{JELYF, BALL}, {IRON, WISP}, {RIME_HOUND, CRYSTAL}},                   // 氷晶の回廊
            {{DEKA, SOOT, JELYF}, {WISP, MASKLING, GURI}, {CRYSTAL, GAZER, HUSK}},  // 星の聖域
            {{BALL, SOOT, DEKA}, {GURI, YUMMY}, {SCORPION, GAZER, SICKLE}},         // 砂に眠る都
            {{KASA, GROSSPIDER, JELYF}, {YUMMY, GURI}, {SICKLE, RIME_HOUND}},       // 胞子の谷
            {{SOOT, BALL}, {IRON, GURI, MASKLING}, {HUSK, CRYSTAL}},                // 止まった大時計
            {{SOOT, WISP}, {MASKLING, TATSU, WISP}, {GAZER, HUSK, SICKLE, RIME_HOUND, SCORPION, CRYSTAL}}, // 夜の底
        };
        const int index = static_cast<int>(_realm);
        const Habitat& home = habitats.at(index >= 0 && index < static_cast<int>(habitats.size()) ? index : 0);
        std::vector<ENEMY_TYPE> out;
        const auto append = [&out](const std::vector<ENEMY_TYPE>& _from) { out.insert(out.end(), _from.begin(), _from.end()); };
        if (_depth <= 5) { append(home.weak); }
        if (_depth >= 3) { append(home.mid); }
        if (_depth >= 7) { append(home.strong); }
        if (_depth >= 11) { append(home.strong); } // 深い階では手ごわい影が増える
        return out;
    }

    static Enemy createRandom(int id, const std::vector<std::vector<SDL_Rect>>& spriteClips, Ivec2 spawnPos)
    {
        const auto type = static_cast<ENEMY_TYPE>(random_num(random_engine) % static_cast<int>(ENEMY_NORMAL_NUMBER));
        return create(type, id, spriteClips, spawnPos);
    }
};
