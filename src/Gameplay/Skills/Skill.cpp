#include "Gameplay/Skills/Skill.h"

#include <vector>

#include "GenerateDungeon/Const.h"

namespace
{
/// @brief 全灯技の定義（SKILL_ID の並びと一致させる）
const std::vector<SkillData>& allSkills()
{
    static const std::vector<SkillData> skills = {
        {SKILL_NONE, "なし", 0.0, SkillShape::SELF, 0, 0, SkillEffect::NONE, 0,
         "灯技が セットされていない"},
        {SKILL_LANTERN_BASH, "灯籠打ち", 1.5, SkillShape::FRONT_TILE, 1, 2, SkillEffect::KNOCKBACK, 1,
         "ランタンで打ちすえ、正面の敵を1マスふきとばす"},
        {SKILL_SPARK_NEEDLE, "火花針", 1.2, SkillShape::LINE, 4, 3, SkillEffect::STUN, 1,
         "直線4マスへ火花の針＋1ターンしびれさせる"},
        {SKILL_HEAVEN_DRUM, "天つづみ", 1.4, SkillShape::ADJACENT_ALL, 1, 5, SkillEffect::NONE, 0,
         "雷雲のつづみを打ち、周囲8マスの敵すべてを撃つ"},
        {SKILL_WARM_LIGHT, "ぬくもり灯", 0.0, SkillShape::SELF, 0, 5, SkillEffect::HEAL_SELF, SKILL_HEAL_PERCENT,
         "あたたかい灯で 自分の最大HPの40%を回復する"},
        {SKILL_BELL_HAMMER, "鐘つき", 1.6, SkillShape::FRONT_TILE, 1, 3, SkillEffect::KNOCKBACK, 1,
         "撞木のような重い一撃で 正面の敵をふきとばす"},
        {SKILL_DUSK_BREATH, "宵の吐息", 1.3, SkillShape::LINE, 3, 4, SkillEffect::STUN, 1,
         "直線3マスへ夕闇の息＋1ターンしびれさせる"},
        {SKILL_BONFIRE_WAVE, "篝火の帯", 1.35, SkillShape::LINE_PIERCE, 4, 4, SkillEffect::NONE, 0,
         "直線4マスの敵すべてを 燃える帯で焼き払う"},
        {SKILL_TIDE_SPEAR, "潮の槍", 1.5, SkillShape::LINE_PIERCE, 5, 5, SkillEffect::KNOCKBACK, 1,
         "直線5マスの敵を貫き、まとめて押し流す"},
        {SKILL_ROOT_SIP, "吸い根", 1.25, SkillShape::FRONT_TILE, 1, 3, SkillEffect::DRAIN, SKILL_DRAIN_PERCENT,
         "正面の敵に根を張り、与えたダメージの50%を回復"},
        {SKILL_LULLABY_POLLEN, "子守の花粉", 0.0, SkillShape::ADJACENT_ALL, 1, 5, SkillEffect::SLEEP, SKILL_LULLABY_TURNS,
         "周囲8マスの敵を3ターンねむらせる"},
        {SKILL_INK_BOMB, "墨つぶて", 1.25, SkillShape::LINE, 4, 3, SkillEffect::POISON, SKILL_INK_POISON_TURNS,
         "直線4マスへ毒の墨を投げる＋5ターンどく状態"},
        {SKILL_MOON_CUT, "三日月斬り", 1.3, SkillShape::FRONT_TILE, 1, 2, SkillEffect::HIGH_CRIT, 100,
         "月の刃で 正面に必ず会心の一撃をあたえる"},
        {SKILL_FEATHER_FLURRY, "乱れ羽", 0.65, SkillShape::FRONT_TILE, 1, 3, SkillEffect::MULTI_HIT, SKILL_FLURRY_HITS,
         "正面の敵に3連続攻撃（手わざ師と好相性）"},
        {SKILL_EARTH_RUMBLE, "地鳴り", 1.55, SkillShape::TWO_TILE_RADIUS, 2, 6, SkillEffect::NONE, 0,
         "足もとを鳴らし、周囲2マスの敵すべてを揺さぶる"},
        {SKILL_FROST_RAY, "霜の光条", 1.4, SkillShape::LINE, 5, 4, SkillEffect::STUN, 2,
         "直線5マスへ凍てつく光＋2ターン行動不能にする"},
        {SKILL_TAILWIND, "追い風", 0.0, SkillShape::SELF, 0, 6, SkillEffect::SPEED_UP, SKILL_TAILWIND_TURNS,
         "4ターンのあいだ 1ターンに2回行動できる"},
        {SKILL_SELF_BURN, "捨て身の灯", 2.1, SkillShape::FRONT_TILE, 1, 4, SkillEffect::RECOIL, SKILL_RECOIL_PERCENT,
         "身を焦がす2.1倍の一撃（与ダメージの25%が返る）"},
        {SKILL_DAWN_BELL, "夜明けの鐘", 0.0, SkillShape::PARTY_HEAL, 0, 6, SkillEffect::HEAL_PARTY, SKILL_DAWN_BELL_PERCENT,
         "味方全体のHP30%回復＆どく・しびれ・ねむり解除"},
        // ここから下は灯守ランクで覚える
        {SKILL_STONE_HAIL, "つぶて落とし", 1.45, SkillShape::LINE, 3, 4, SkillEffect::STUN, 1,
         "直線3マスへ岩を落とす＋1ターンしびれさせる", RANK_WICK},
        {SKILL_WHIRL_FAN, "旋風のおうぎ", 1.1, SkillShape::ADJACENT_ALL, 1, 4, SkillEffect::KNOCKBACK, 1,
         "周囲8マスの敵をまとめてふきとばす", RANK_WICK},
        {SKILL_MIRROR_SHARD, "鏡のかけら", 1.15, SkillShape::LINE_PIERCE, 4, 5, SkillEffect::HIGH_CRIT, 100,
         "直線4マスを貫く鏡の刃。必ず会心の一撃になる", RANK_WICK},
        {SKILL_STARFALL, "星くず雨", 1.35, SkillShape::TWO_TILE_RADIUS, 2, 5, SkillEffect::NONE, 0,
         "星のかけらを降らせ、周囲2マスの敵すべてを撃つ", RANK_CANDLE},
        {SKILL_NIGHT_DEW, "夜露の毒", 0.7, SkillShape::TWO_TILE_RADIUS, 2, 5, SkillEffect::POISON, SKILL_INK_POISON_TURNS,
         "周囲2マスへ毒の露を降らせ、5ターンどく状態に", RANK_CANDLE},
        {SKILL_DEEP_BREATH, "深呼吸", 0.0, SkillShape::SELF, 0, 9, SkillEffect::HEAL_SELF, SKILL_DEEP_BREATH_PERCENT,
         "息をととのえ、自分の最大HPの70%を回復する", RANK_CANDLE},
        {SKILL_THORN_CAGE, "いばらの檻", 0.9, SkillShape::TWO_TILE_RADIUS, 2, 6, SkillEffect::STUN, 1,
         "周囲2マスの敵をいばらで捕らえ、動きを止める", RANK_LANTERN},
        {SKILL_SNOW_LULLABY, "雪の子守歌", 0.6, SkillShape::LINE_PIERCE, 4, 5, SkillEffect::SLEEP, 2,
         "直線4マスの敵すべてを2ターンねむらせる", RANK_LANTERN},
        {SKILL_SUNSET_FEAST, "夕焼け喰い", 1.05, SkillShape::ADJACENT_ALL, 1, 5, SkillEffect::DRAIN, SKILL_DRAIN_PERCENT,
         "周囲8マスを襲い、与えたダメージの50%を回復", RANK_LANTERN},
        {SKILL_COMET_THRUST, "彗星突き", 1.95, SkillShape::LINE, 3, 5, SkillEffect::RECOIL, 20,
         "直線3マスへ1.95倍の突進（与ダメージの20%が返る）", RANK_BONFIRE},
        {SKILL_FIREWORKS, "百火繚乱", 0.62, SkillShape::LINE, 4, 5, SkillEffect::MULTI_HIT, 4,
         "直線4マスの敵へ 花火を4連発で打ちこむ", RANK_BONFIRE},
        {SKILL_GREAT_DAWN, "大黎明", 1.9, SkillShape::TWO_TILE_RADIUS, 2, 12, SkillEffect::NONE, 0,
         "夜明けの光を呼び、周囲2マスを焼きつくす大技", RANK_LIGHTHOUSE},
    };
    return skills;
}
} // namespace

const SkillData& SkillDatabase::Get(SKILL_ID _id)
{
    const auto& skills = allSkills();
    const auto index = static_cast<size_t>(_id);
    return index < skills.size() ? skills[index] : skills[SKILL_NONE];
}

std::string SkillDatabase::GetShapeLabel(SkillShape _shape, int _range)
{
    switch (_shape)
    {
    case SkillShape::FRONT_TILE:      return "正面1マス";
    case SkillShape::LINE:            return "直線" + std::to_string(_range) + "マス";
    case SkillShape::LINE_PIERCE:     return "直線貫通" + std::to_string(_range) + "マス";
    case SkillShape::ADJACENT_ALL:    return "周囲8マス";
    case SkillShape::TWO_TILE_RADIUS: return "周囲2マス広範囲";
    case SkillShape::SELF:            return "じぶん";
    case SkillShape::PARTY_HEAL:      return "味方全体";
    default:                          return "-";
    }
}

std::string SkillDatabase::GetEffectLabel(const SkillData& _skill)
{
    const std::string value = std::to_string(_skill.effectValue);
    switch (_skill.effect)
    {
    case SkillEffect::HEAL_SELF:  return "HPを" + value + "%回復";
    case SkillEffect::HEAL_PARTY: return "全員のHPを" + value + "%回復";
    case SkillEffect::STUN:       return "しびれ " + value + "ターン";
    case SkillEffect::KNOCKBACK:  return value + "マス ふきとばす";
    case SkillEffect::POISON:     return "どく " + value + "ターン";
    case SkillEffect::SLEEP:      return "ねむり " + value + "ターン";
    case SkillEffect::DRAIN:      return "与えた" + value + "%を回復";
    case SkillEffect::SPEED_UP:   return "倍速 " + value + "ターン";
    case SkillEffect::MULTI_HIT:  return value + "回 続けて当たる";
    case SkillEffect::HIGH_CRIT:  return "かならず会心";
    case SkillEffect::RECOIL:     return "与えた" + value + "%が返る";
    default:                      return "なし";
    }
}
