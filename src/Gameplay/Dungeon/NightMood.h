#pragma once

#include <string>

#include "GenerateDungeon/Mission.h"

/// @brief 夜模様。階ごとに変わる夜の性格
enum NIGHT_MOOD
{
    MOOD_CALM = 0,      // なぎの夜
    MOOD_REST,          // 灯だまり
    MOOD_FOG,           // 濃い霧の夜
    MOOD_TREASURE,      // 宝さがしの夜
    MOOD_SLUMBER,       // 寝静まった広間
    MOOD_STARFALL,      // 星降る夜
    MOOD_HASTE,         // 夜が迫る
    MOOD_TWISTED,       // 道がねじれた夜
    MOOD_VOICES,        // 呼び声の夜

    NIGHT_MOOD_COUNT
};

struct NightMoodInfo
{
    NIGHT_MOOD id = MOOD_CALM;
    std::string name;
    std::string effect;     // その階で変わること
    unsigned color = 0xFFFFFF;
};

class NightMoods
{
public:
    static const NightMoodInfo& Get(NIGHT_MOOD _id);

    /// @brief 主の階の前などにはさむ、影のいない休み場か
    static bool IsRestFloor(const Mission& _mission, int _floor);

    /// @brief その階の夜模様を選ぶ。前の階と同じものは続けない
    static NIGHT_MOOD Choose(const Mission& _mission, int _floor, NIGHT_MOOD _previous, int _roll);
};
