#include "GenerateDungeon/Player.h"

Player::Player(int _x, int _y, int _maxHP, int _STR, int _VIT)
: Character(_x, _y, _maxHP, _STR, _VIT, ALIVE, DOWN, PLAYER, "灯守"), level(1), exp(0)
{
    setSkillSlot(0, SKILL_LANTERN_BASH);
    setSkillSlot(1, SKILL_SPARK_NEEDLE);
    setSkillSlot(2, SKILL_HEAVEN_DRUM);
    setSkillSlot(3, SKILL_WARM_LIGHT);
    setAbility(ABILITY_FLARE_UP);
}

bool Player::levelUp(int _exp)
{
    exp += _exp;
    if(exp >= level * PLAYER_EXP)
    {
        exp = 0;
        level++;
        maxHP += 10;
        nowHP += 10;
        STR += 2;
        VIT += 2;
        return true;
    }
    return false;
}

void Player::reset()
{
    nowHP = maxHP;
    mState = ALIVE;
    mDir = DOWN;
    level = 1;
    exp = 0;
    mSpecialCooldown = 0;
    mSkillCooldowns.fill(0);
    mEmberHeartUsed = false;
    mFlameBoost = {};
    clearStatusConditions();
    mOil = mMaxOil;
}

void Player::setOil(int _oil)
{
    if (_oil < 0)
    {
        mOil = 0;
    }
    else if (_oil > mMaxOil)
    {
        mOil = mMaxOil;
    }
    else
    {
        mOil = _oil;
    }
}

int Player::restoreOil(int _amount)
{
    if (_amount <= 0)
    {
        return 0;
    }
    const int prev = mOil;
    setOil(mOil + _amount);
    return mOil - prev;
}

void Player::applyMetaStats(int _level, int _exp, int _maxHP, int _STR, int _VIT)
{
    reset();
    level = _level;
    exp = _exp;
    maxHP = _maxHP;
    nowHP = _maxHP;
    STR = _STR;
    VIT = _VIT;
}

void Player::setMaxOil(int _maxOil)
{
    mMaxOil = _maxOil > 0 ? _maxOil : OIL_MAX;
    setOil(mOil);
}

void Player::boostStats(int _strBonus, int _vitBonus)
{
    STR += _strBonus;
    VIT += _vitBonus;
}
