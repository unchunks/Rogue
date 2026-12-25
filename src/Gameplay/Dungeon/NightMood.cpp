#include "Gameplay/Dungeon/NightMood.h"

#include <array>
#include <vector>

#include "GenerateDungeon/Const.h"

const NightMoodInfo& NightMoods::Get(NIGHT_MOOD _id)
{
    // NIGHT_MOOD の並びと一致させる
    static const std::vector<NightMoodInfo> infos = {
        {MOOD_CALM, "なぎの夜", "風のない しずかな夜", 0xA8C4E8},
        {MOOD_REST, "灯だまり", "影は いない。息をついていこう", 0xFFD07A},
        {MOOD_FOG, "濃い霧の夜", "遠くの影が 見えない。影からも 見つかりにくい", 0xB8C8D0},
        {MOOD_TREASURE, "宝さがしの夜", "道具が多い。罠も多い", 0xFFDC5A},
        {MOOD_SLUMBER, "寝静まった広間", "影は 眠っている。そばを通ると 起きることがある", 0x9CB0FF},
        {MOOD_STARFALL, "星降る夜", "灯技の待ちが 2倍の速さで減る", 0x9CE8FF},
        {MOOD_HASTE, "夜が迫る", "油が早く減る。階段の場所は わかっている", 0xFF8A5A},
        {MOOD_TWISTED, "道がねじれた夜", "いつもと ちがう道が つづいている", 0xD0A0FF},
        {MOOD_VOICES, "呼び声の夜", "迷い子の声が 聞こえる。影も 遠くから気づく", 0xFFE690},
    };
    const auto index = static_cast<size_t>(_id);
    return index < infos.size() ? infos[index] : infos[0];
}

bool NightMoods::IsRestFloor(const Mission& _mission, int _floor)
{
    const MissionTraits& traits = _mission.getTraits();
    if (traits.endless)
    {
        return _floor % ENDLESS_BOSS_INTERVAL == ENDLESS_BOSS_INTERVAL - 1;
    }
    const int last = _mission.getFloorCount();
    if (traits.bossRush || last < REST_FLOOR_MIN_FLOORS)
    {
        return false;
    }
    return (traits.boss != ENEMY_TYPE_NUMBER && _floor == last - 1) || (last >= REST_FLOOR_MIN_FLOORS * 2 - 1 && _floor == last / 2);
}

NIGHT_MOOD NightMoods::Choose(const Mission& _mission, int _floor, NIGHT_MOOD _previous, int _roll)
{
    if (IsRestFloor(_mission, _floor))
    {
        return MOOD_REST;
    }
    const bool boss = _mission.getBossForFloor(_floor) != ENEMY_TYPE_NUMBER;
    if (boss && !_mission.getTraits().bossRush)
    {
        return MOOD_CALM; // 主との戦いに、ほかの変わりごとを重ねない
    }
    if (_floor <= 1 && _mission.getTraits().threat <= 0 && !_mission.isEndless())
    {
        return MOOD_CALM; // はじめての依頼は、しずかな夜から始める
    }

    std::array<int, NIGHT_MOOD_COUNT> weight{};
    weight[MOOD_CALM] = 12;
    weight[MOOD_FOG] = boss ? 0 : 14;
    weight[MOOD_TREASURE] = 14;
    weight[MOOD_SLUMBER] = boss || _floor <= 1 ? 0 : 12;
    weight[MOOD_STARFALL] = 14;
    weight[MOOD_HASTE] = 12;
    weight[MOOD_TWISTED] = 10;
    weight[MOOD_VOICES] = 12;
    // 土地ごとに、よくある夜模様がちがう
    switch (_mission.getRealmForFloor(_floor))
    {
    case REALM_FOREST:    weight[MOOD_VOICES] += 12; break;
    case REALM_FUNGAL:    weight[MOOD_SLUMBER] += _floor > 1 ? 14 : 0; break;
    case REALM_RUINS:     weight[MOOD_TREASURE] += 14; break;
    case REALM_MIST:      weight[MOOD_FOG] += boss ? 0 : 20; break;
    case REALM_DESERT:    weight[MOOD_TWISTED] += 18; break;
    case REALM_VOLCANO:   weight[MOOD_HASTE] += 16; break;
    case REALM_ICE:       weight[MOOD_SLUMBER] += boss || _floor <= 1 ? 0 : 16; break;
    case REALM_CLOCKWORK: weight[MOOD_HASTE] += 14; break;
    case REALM_SANCTUM:   weight[MOOD_STARFALL] += 20; break;
    default: break;
    }
    if (_floor > 1)
    {
        weight[static_cast<size_t>(_previous)] = 0;
    }

    int total = 0;
    for (int w : weight)
    {
        total += w;
    }
    int pick = _roll % total;
    for (int i = 0; i < static_cast<int>(NIGHT_MOOD_COUNT); ++i)
    {
        pick -= weight[static_cast<size_t>(i)];
        if (pick < 0)
        {
            return static_cast<NIGHT_MOOD>(i);
        }
    }
    return MOOD_CALM;
}
