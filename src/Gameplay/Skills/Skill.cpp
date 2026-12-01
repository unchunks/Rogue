#include "Gameplay/Skills/Skill.h"

#include "GenerateDungeon/Const.h"

const SkillData& SkillDatabase::Get(SKILL_ID _id)
{
    static const SkillData kNone{
        SKILL_NONE, "なし", 0.0, SkillShape::SELF, 0, 0, SkillEffect::NONE, 0,
        "わざが セットされていない"
    };
    static const SkillData kTackle{
        SKILL_TACKLE, "たいあたり", 1.5, SkillShape::FRONT_TILE, 1, 2, SkillEffect::KNOCKBACK, 1,
        "正面の敵に高威力ダメージ＋1マスふきとばし"
    };
    static const SkillData kThunderShock{
        SKILL_THUNDER_SHOCK, "でんきショック", 1.2, SkillShape::LINE, 4, 3, SkillEffect::STUN, 1,
        "直線4マス攻撃＋1ターンしびれ状態にする"
    };
    static const SkillData kThunderbolt{
        SKILL_THUNDERBOLT, "10まんボルト", 1.4, SkillShape::ADJACENT_ALL, 1, 5, SkillEffect::NONE, 0,
        "周囲8マスの敵すべてに電撃ダメージ"
    };
    static const SkillData kHealPulse{
        SKILL_HEAL_PULSE, "いやしのひかり", 0.0, SkillShape::SELF, 0, 5, SkillEffect::HEAL_SELF, SKILL_HEAL_PERCENT,
        "自分のHPを最大HPの40%回復する"
    };
    static const SkillData kIronTail{
        SKILL_IRON_TAIL, "アイアンテール", 1.6, SkillShape::FRONT_TILE, 1, 3, SkillEffect::KNOCKBACK, 1,
        "正面の敵に強力な打撃＋1マスふきとばし"
    };
    static const SkillData kDragonBreath{
        SKILL_DRAGON_BREATH, "りゅうのいぶき", 1.3, SkillShape::LINE, 3, 4, SkillEffect::STUN, 1,
        "直線3マスに竜の息吹＋1ターンしびれ状態"
    };
    static const SkillData kFlamethrower{
        SKILL_FLAMETHROWER, "かえんほうしゃ", 1.35, SkillShape::LINE_PIERCE, 4, 4, SkillEffect::NONE, 0,
        "直線4マスの敵すべてを貫通して焼き払う"
    };
    static const SkillData kHydroPump{
        SKILL_HYDRO_PUMP, "ハイドロポンプ", 1.5, SkillShape::LINE_PIERCE, 5, 5, SkillEffect::KNOCKBACK, 1,
        "直線5マスの敵を貫通＋ふきとばす激流"
    };
    static const SkillData kGigaDrain{
        SKILL_GIGA_DRAIN, "ギガドレイン", 1.25, SkillShape::FRONT_TILE, 1, 3, SkillEffect::DRAIN, SKILL_DRAIN_PERCENT,
        "正面攻撃＋与えたダメージの50%を吸収回復"
    };
    static const SkillData kSleepPowder{
        SKILL_SLEEP_POWDER, "ねむりごな", 0.0, SkillShape::ADJACENT_ALL, 1, 5, SkillEffect::SLEEP, SKILL_SLEEP_POWDER_TURNS,
        "周囲8マスの敵を3ターンねむり状態にする"
    };
    static const SkillData kSludgeBomb{
        SKILL_SLUDGE_BOMB, "ヘドロばくだん", 1.25, SkillShape::LINE, 4, 3, SkillEffect::POISON, SKILL_SLUDGE_POISON_TURNS,
        "直線4マス攻撃＋5ターンどく状態にする"
    };
    static const SkillData kSlash{
        SKILL_SLASH, "きりさく", 1.3, SkillShape::FRONT_TILE, 1, 2, SkillEffect::HIGH_CRIT, 100,
        "正面に必ず会心の一撃となる鋭い斬撃"
    };
    static const SkillData kFurySwipes{
        SKILL_FURY_SWIPES, "みだれひっかき", 0.65, SkillShape::FRONT_TILE, 1, 3, SkillEffect::MULTI_HIT, SKILL_FURY_HITS,
        "正面の敵に3連続攻撃（テクニシャンと好相性）"
    };
    static const SkillData kEarthquake{
        SKILL_EARTHQUAKE, "じしん", 1.55, SkillShape::TWO_TILE_RADIUS, 2, 6, SkillEffect::NONE, 0,
        "周囲2マス以内の敵すべてを揺らす大範囲攻撃"
    };
    static const SkillData kIceBeam{
        SKILL_ICE_BEAM, "れいとうビーム", 1.4, SkillShape::LINE, 5, 4, SkillEffect::STUN, 2,
        "直線5マスに冷気弾＋2ターン行動不能にする"
    };
    static const SkillData kAgility{
        SKILL_AGILITY, "こうそくいどう", 0.0, SkillShape::SELF, 0, 6, SkillEffect::SPEED_UP, SKILL_AGILITY_TURNS,
        "自分を4ターン倍速（1ターン2回行動）にする"
    };
    static const SkillData kDoubleEdge{
        SKILL_DOUBLE_EDGE, "すてみタックル", 2.1, SkillShape::FRONT_TILE, 1, 4, SkillEffect::RECOIL, SKILL_RECOIL_PERCENT,
        "正面に超威力2.1倍突撃（与ダメの25%反動）"
    };
    static const SkillData kHealBell{
        SKILL_HEAL_BELL, "いやしのすず", 0.0, SkillShape::PARTY_HEAL, 0, 6, SkillEffect::HEAL_PARTY, SKILL_HEAL_BELL_PERCENT,
        "味方全体のHP30%回復＆どく・しびれ・ねむり解除"
    };

    switch (_id)
    {
    case SKILL_TACKLE:        return kTackle;
    case SKILL_THUNDER_SHOCK: return kThunderShock;
    case SKILL_THUNDERBOLT:   return kThunderbolt;
    case SKILL_HEAL_PULSE:    return kHealPulse;
    case SKILL_IRON_TAIL:     return kIronTail;
    case SKILL_DRAGON_BREATH: return kDragonBreath;
    case SKILL_FLAMETHROWER:  return kFlamethrower;
    case SKILL_HYDRO_PUMP:    return kHydroPump;
    case SKILL_GIGA_DRAIN:    return kGigaDrain;
    case SKILL_SLEEP_POWDER:  return kSleepPowder;
    case SKILL_SLUDGE_BOMB:   return kSludgeBomb;
    case SKILL_SLASH:         return kSlash;
    case SKILL_FURY_SWIPES:   return kFurySwipes;
    case SKILL_EARTHQUAKE:    return kEarthquake;
    case SKILL_ICE_BEAM:      return kIceBeam;
    case SKILL_AGILITY:       return kAgility;
    case SKILL_DOUBLE_EDGE:   return kDoubleEdge;
    case SKILL_HEAL_BELL:     return kHealBell;
    case SKILL_NONE:
    case SKILL_ID_NUMBER:
    default:
        return kNone;
    }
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
