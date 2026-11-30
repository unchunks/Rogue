#include "Gameplay/Skills/Skill.h"

#include "GenerateDungeon/Const.h"

const SkillData& SkillDatabase::Get(SKILL_ID _id)
{
    static const SkillData kNone{
        SKILL_NONE, "なし", 0.0, SkillShape::SELF, 0, 0, SkillEffect::NONE, 0
    };
    static const SkillData kTackle{
        SKILL_TACKLE, "たいあたり", 1.5, SkillShape::FRONT_TILE, 1, 2, SkillEffect::KNOCKBACK, 1
    };
    static const SkillData kThunderShock{
        SKILL_THUNDER_SHOCK, "でんきショック", 1.2, SkillShape::LINE, 4, 3, SkillEffect::STUN, 1
    };
    static const SkillData kThunderbolt{
        SKILL_THUNDERBOLT, "10まんボルト", 1.4, SkillShape::ADJACENT_ALL, 1, 5, SkillEffect::NONE, 0
    };
    static const SkillData kHealPulse{
        SKILL_HEAL_PULSE, "いやしのひかり", 0.0, SkillShape::SELF, 0, 5, SkillEffect::HEAL_SELF, SKILL_HEAL_PERCENT
    };
    static const SkillData kIronTail{
        SKILL_IRON_TAIL, "アイアンテール", 1.6, SkillShape::FRONT_TILE, 1, 3, SkillEffect::KNOCKBACK, 1
    };
    static const SkillData kDragonBreath{
        SKILL_DRAGON_BREATH, "りゅうのいぶき", 1.3, SkillShape::LINE, 3, 4, SkillEffect::STUN, 1
    };

    switch (_id)
    {
    case SKILL_TACKLE:
        return kTackle;
    case SKILL_THUNDER_SHOCK:
        return kThunderShock;
    case SKILL_THUNDERBOLT:
        return kThunderbolt;
    case SKILL_HEAL_PULSE:
        return kHealPulse;
    case SKILL_IRON_TAIL:
        return kIronTail;
    case SKILL_DRAGON_BREATH:
        return kDragonBreath;
    case SKILL_NONE:
    case SKILL_ID_NUMBER:
    default:
        return kNone;
    }
}
