#include "GenerateDungeon/Player.h"

Player::Player(int _x, int _y, int _maxHP, int _STR, int _VIT)
: Character(_x, _y, _maxHP, _STR, _VIT, ALIVE, DOWN, PLAYER, "　プレイヤー　"), level(1), exp(0)
{
    setSkillSlot(0, SKILL_TACKLE);
    setSkillSlot(1, SKILL_THUNDER_SHOCK);
    setSkillSlot(2, SKILL_THUNDERBOLT);
    setSkillSlot(3, SKILL_HEAL_PULSE);
    setAbility(ABILITY_BLAZE);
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
    mSturdyUsed = false;
    clearStatusConditions();
    mBelly = BELLY_MAX;
}

void Player::setBelly(int _belly)
{
    if (_belly < 0)
    {
        mBelly = 0;
    }
    else if (_belly > BELLY_MAX)
    {
        mBelly = BELLY_MAX;
    }
    else
    {
        mBelly = _belly;
    }
}

int Player::restoreBelly(int _amount)
{
    if (_amount <= 0)
    {
        return 0;
    }
    const int prev = mBelly;
    setBelly(mBelly + _amount);
    return mBelly - prev;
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