#include "Gameplay/Dungeon/GiftFlame.h"

#include <algorithm>
#include <random>

#include "GenerateDungeon/Const.h"

extern std::mt19937 random_engine;

namespace
{
std::string percent(int _value)
{
    return std::to_string(_value) + "%";
}
} // namespace

const GiftFlameInfo& GiftFlames::Get(GIFT_FLAME _id)
{
    // GIFT_FLAME の並びと一致させる
    static const std::vector<GiftFlameInfo> infos = {
        {FLAME_STRIKE, "打ち火", "ふつうの攻撃の威力が " + percent(FLAME_STRIKE_PERCENT) + " 上がる", 3, 0xFF9A4A},
        {FLAME_SKILL, "帯火", "灯技の威力が " + percent(FLAME_SKILL_PERCENT) + " 上がる", 3, 0xFF6E5A},
        {FLAME_VIGOR, "熾火", "最大HPが " + percent(FLAME_VIGOR_PERCENT) + " 増え、同じだけ回復", 3, 0xFF5A6E},
        {FLAME_GUARD, "守り火", "受けるダメージが " + percent(FLAME_GUARD_PERCENT) + " 減る", 3, 0x6EA8FF},
        {FLAME_CRITICAL, "尖り火", "会心の一撃が " + percent(FLAME_CRITICAL_PERCENT) + " 出やすくなる", 3, 0xFFE05A},
        {FLAME_BRINK, "背水の火", "HPが半分以下のあいだ、威力が " + percent(FLAME_BRINK_PERCENT) + " 上がる", 2, 0xE0445A},
        {FLAME_MEND, "癒し火", "影を倒すたびに、HPが " + percent(FLAME_MEND_PERCENT) + " もどる", 2, 0x7CF09A},
        {FLAME_RELAY, "渡り火", "影を倒すたびに、灯技の待ちが 1 減る", 2, 0x8CF0E8},
        {FLAME_LEAP, "飛び火", "倒した影のとなりにいる影へ、火が燃えうつる", 2, 0xFFB03C},
        {FLAME_HEARTH, "宿り火", "階を降りるたびに、灯守と仲間のHPが " + percent(FLAME_HEARTH_PERCENT) + " もどる", 2, 0xFFC890},
        {FLAME_COMPANION, "連れ火", "仲間のHP・STR・VITが " + percent(FLAME_COMPANION_PERCENT) + " 上がり、傷も治る", 3, 0x9CF070},
        {FLAME_THRIFT, "倹約の火", "ランタンの油が " + percent(FLAME_THRIFT_PERCENT) + " 減りにくくなる", 2, 0xD8B46E},
        {FLAME_GLEAN, "拾い火", "影が道具を落とす見込みが " + percent(FLAME_GLEAN_PERCENT) + " 上がる", 2, 0xF0D860},
        {FLAME_GUIDE, "道しるべの火", "どの階でも、階段の場所がわかる", 1, 0x7CD8FF},
        {FLAME_CALL, "呼び火", "どの階でも、迷い子の場所がわかる", 1, 0xFFE68C},
        {FLAME_REVEAL, "照らし火", "どの階でも、罠と隠れた道具が見える", 1, 0xC8A0FF},
    };
    const auto index = static_cast<size_t>(_id);
    return index < infos.size() ? infos[index] : infos[0];
}

bool GiftFlames::add(GIFT_FLAME _id)
{
    int& level = mLevels[static_cast<size_t>(_id)];
    if (level >= Get(_id).maxLevel)
    {
        return false;
    }
    ++level;
    return true;
}

int GiftFlames::total() const
{
    int sum = 0;
    for (int level : mLevels)
    {
        sum += level;
    }
    return sum;
}

std::vector<GIFT_FLAME> GiftFlames::offer(int _count, bool _hasPartners) const
{
    std::vector<GIFT_FLAME> pool;
    for (int i = 0; i < static_cast<int>(GIFT_FLAME_COUNT); ++i)
    {
        const GIFT_FLAME id = static_cast<GIFT_FLAME>(i);
        if (level(id) < Get(id).maxLevel && (id != FLAME_COMPANION || _hasPartners))
        {
            pool.push_back(id);
        }
    }
    std::shuffle(pool.begin(), pool.end(), random_engine);
    if (static_cast<int>(pool.size()) > _count)
    {
        pool.resize(static_cast<size_t>(std::max(0, _count)));
    }
    return pool;
}

FlameBoost GiftFlames::boost() const
{
    FlameBoost out;
    out.strike = level(FLAME_STRIKE) * FLAME_STRIKE_PERCENT;
    out.skill = level(FLAME_SKILL) * FLAME_SKILL_PERCENT;
    out.guard = level(FLAME_GUARD) * FLAME_GUARD_PERCENT;
    out.critical = level(FLAME_CRITICAL) * FLAME_CRITICAL_PERCENT;
    out.brink = level(FLAME_BRINK) * FLAME_BRINK_PERCENT;
    return out;
}
