#include "GenerateDungeon/Partner.h"

#include <algorithm>

extern SDL_Renderer* gRenderer;

PartnerSpeciesInfo Partner::GetSpeciesInfo(PARTNER_SPECIES _species)
{
    switch (_species)
    {
    case SPECIES_BULBASAUR:
        return PartnerSpeciesInfo{
            SPECIES_BULBASAUR,
            "フシギダネ",
            95,
            16,
            18,
            ABILITY_IMMUNITY,
            SKILL_GIGA_DRAIN,
            SKILL_SLEEP_POWDER,
            SDL_Color{120, 240, 140, 255}
        };
    case SPECIES_CHARMANDER:
        return PartnerSpeciesInfo{
            SPECIES_CHARMANDER,
            "ヒトカゲ",
            85,
            21,
            14,
            ABILITY_BLAZE,
            SKILL_FLAMETHROWER,
            SKILL_SLASH,
            SDL_Color{255, 145, 95, 255}
        };
    case SPECIES_SQUIRTLE:
        return PartnerSpeciesInfo{
            SPECIES_SQUIRTLE,
            "ゼニガメ",
            95,
            17,
            20,
            ABILITY_STURDY,
            SKILL_HYDRO_PUMP,
            SKILL_HEAL_BELL,
            SDL_Color{120, 200, 255, 255}
        };
    case SPECIES_EEVEE:
        return PartnerSpeciesInfo{
            SPECIES_EEVEE,
            "イーブイ",
            90,
            18,
            17,
            ABILITY_TECHNICIAN,
            SKILL_FURY_SWIPES,
            SKILL_AGILITY,
            SDL_Color{235, 195, 145, 255}
        };
    case SPECIES_PIKACHU:
    default:
        return PartnerSpeciesInfo{
            SPECIES_PIKACHU,
            "ピカチュウ",
            85,
            19,
            15,
            ABILITY_STATIC,
            SKILL_THUNDER_SHOCK,
            SKILL_THUNDERBOLT,
            SDL_Color{255, 235, 95, 255}
        };
    }
}

PARTNER_SPECIES Partner::SpeciesFromName(const std::string& _name)
{
    if (_name == "フシギダネ")
    {
        return SPECIES_BULBASAUR;
    }
    if (_name == "ヒトカゲ")
    {
        return SPECIES_CHARMANDER;
    }
    if (_name == "ゼニガメ")
    {
        return SPECIES_SQUIRTLE;
    }
    if (_name == "イーブイ")
    {
        return SPECIES_EEVEE;
    }
    if (_name == "ピカチュウ")
    {
        return SPECIES_PIKACHU;
    }
    return SPECIES_PIKACHU;
}

int Partner::ComputeMaxHP(PARTNER_SPECIES _species, int _level)
{
    const PartnerSpeciesInfo info = GetSpeciesInfo(_species);
    const int lv = std::max(1, _level);
    return info.baseHP + (lv - 1) * PARTNER_LEVEL_UP_HP_BONUS;
}

int Partner::ComputeSTR(PARTNER_SPECIES _species, int _level)
{
    const PartnerSpeciesInfo info = GetSpeciesInfo(_species);
    const int lv = std::max(1, _level);
    return info.baseSTR + (lv - 1) * PARTNER_LEVEL_UP_STR_BONUS;
}

int Partner::ComputeVIT(PARTNER_SPECIES _species, int _level)
{
    const PartnerSpeciesInfo info = GetSpeciesInfo(_species);
    const int lv = std::max(1, _level);
    return info.baseVIT + (lv - 1) * PARTNER_LEVEL_UP_VIT_BONUS;
}

Partner::Partner()
    : Partner(SPECIES_PIKACHU, 1, 0, 0)
{
}

Partner::Partner(PARTNER_SPECIES _species, int _level, int _x, int _y)
    : Character(
        _x,
        _y,
        ComputeMaxHP(_species, _level),
        ComputeSTR(_species, _level),
        ComputeVIT(_species, _level),
        ALIVE,
        DOWN,
        PLAYER,
        GetSpeciesInfo(_species).name)
    , mSpecies(_species)
    , mLevel(std::max(1, _level))
    , mExp(0)
    , mRosterIndex(-1)
{
    const PartnerSpeciesInfo info = GetSpeciesInfo(_species);
    mTintColor = info.tint;
    setAbility(info.ability);
    setSkillSlot(0, info.skill1);
    setSkillSlot(1, info.skill2);
    sprile_clips.resize(ANIMATION_FRAMES * static_cast<int>(NO_DIRECTION), {0, 0, 0, 0});
}

Partner::Partner(const RosterMember& _member, int _rosterIndex)
    : Partner(_member.species, _member.level, 0, 0)
{
    if (!_member.name.empty())
    {
        mName = _member.name;
    }
    mExp = std::max(0, _member.exp);
    mRosterIndex = _rosterIndex;
    setAbility(_member.ability);
    setSkillSlot(0, _member.skill1);
    setSkillSlot(1, _member.skill2);
}

void Partner::resetForNewFloor()
{
    isMoved = false;
    mSwappedThisTurn = false;
    resetFloorAbilityState();
    clearStatusConditions();
    mSpecialCooldown = 0;
    mSkillCooldowns.fill(0);
}

void Partner::render(SDL_Rect& _camera)
{
    if (mState == DEAD)
    {
        return;
    }

    const int HP_BAR_H = 5;
    const int safeMaxHp = std::max(1, maxHP);
    SDL_Rect hpBarFrame = {
        mBox.x - _camera.x,
        mBox.y - _camera.y - HP_BAR_H,
        SPRITE_CHAR_WIDTH,
        HP_BAR_H
    };
    SDL_Rect hpBar = {
        mBox.x - _camera.x,
        mBox.y - _camera.y - HP_BAR_H,
        SPRITE_CHAR_WIDTH * std::max(0, nowHP) / safeMaxHp,
        HP_BAR_H
    };

    // 味方専用のシアン系HPバー（敵の緑バーと視覚的に区別）
    SDL_SetRenderDrawColor(gRenderer, 70, 80, 95, 255);
    SDL_RenderFillRect(gRenderer, &hpBarFrame);

    SDL_SetRenderDrawColor(gRenderer, 80, 225, 255, 255);
    SDL_RenderFillRect(gRenderer, &hpBar);

    int spriteNum = static_cast<int>(mDir) * ANIMATION_FRAMES;
    if (isMoved)
    {
        mAnimFrame++;
        if (mAnimFrame >= ANIMATION_FRAMES * FPS / ANIM_SPEED)
        {
            mAnimFrame = 0;
        }
        spriteNum += (mAnimFrame * ANIM_SPEED / FPS);
    }
    else
    {
        mAnimFrame = 0;
    }

    if (spriteNum < 0 || spriteNum >= static_cast<int>(sprile_clips.size()))
    {
        spriteNum = 0;
    }

    mCharTexture.setColor(mTintColor.r, mTintColor.g, mTintColor.b);
    SDL_Rect* clip = sprile_clips.empty() ? nullptr : &sprile_clips[spriteNum];
    mCharTexture.render(mBox.x - _camera.x, mBox.y - _camera.y, clip, receivingDamage);
    mCharTexture.setColor(255, 255, 255);
    receivingDamage = false;
}
