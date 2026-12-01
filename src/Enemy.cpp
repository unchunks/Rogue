#include "GenerateDungeon/Enemy.h"
#include "GenerateDungeon/Partner.h"

Enemy::Enemy(const Enemy& other)
    : Character(other), ID(other.ID), EXP(other.EXP), elapsedTurn(other.elapsedTurn), enemy_type(other.enemy_type)
{
    maxHP = other.maxHP;
    STR   = other.STR;
    VIT   = other.VIT;
    mName = other.mName;
    mBox  = other.mBox;
    mState = other.mState;
    mDir   = other.mDir;
    mCategory  = other.mCategory;
    nowHP  = other.nowHP;
    isMoved = other.isMoved;
    sprile_clips = other.sprile_clips;
    route = other.route;
    goal = other.goal;
    nextPos = other.nextPos;
    mIsBoss = other.mIsBoss;
}

Enemy& Enemy::operator=(const Enemy& other)
{
    if (this != &other)
    {
        Character::operator=(other);
        ID = other.ID;
        EXP = other.EXP;
        elapsedTurn = other.elapsedTurn;
        enemy_type = other.enemy_type;
        route = other.route;
        goal = other.goal;
        nextPos = other.nextPos;
        mIsBoss = other.mIsBoss;
    }
    return *this;
}

Enemy::Enemy(ENEMY_TYPE _enemy_type, int _id)
    : Character(), ID(_id), elapsedTurn(0), mIsBoss(false)
{
    enemy_type = _enemy_type;
    switch(enemy_type)
    {
        case DEKA:
            maxHP = DEKA_HP;
            STR   = DEKA_STR;
            VIT   = DEKA_VIT;
            EXP   = DEKA_EXP;
            mName = "　　デ　カ　　";
            setAbility(ABILITY_TOUGH_BODY);
            setSkillSlot(0, SKILL_EARTHQUAKE);
            break;

        case GURI:
            maxHP = GURI_HP;
            STR   = GURI_STR;
            VIT   = GURI_VIT;
            EXP   = GURI_EXP;
            mName = "　　グ　リ　　";
            setAbility(ABILITY_ROUGH_SKIN);
            setSkillSlot(0, SKILL_TACKLE);
            setSkillSlot(1, SKILL_DOUBLE_EDGE);
            break;

        case JELYF:
            maxHP = JELYF_HP;
            STR   = JELYF_STR;
            VIT   = JELYF_VIT;
            EXP   = JELYF_EXP;
            mName = "　 ジェリフ 　";
            setAbility(ABILITY_STATIC);
            setSkillSlot(0, SKILL_THUNDER_SHOCK);
            setSkillSlot(1, SKILL_ICE_BEAM);
            break;

        case YUMMY:
            maxHP = YUMMY_HP;
            STR   = YUMMY_STR;
            VIT   = YUMMY_VIT;
            EXP   = YUMMY_EXP;
            mName = "　　ヤミー　　";
            setAbility(ABILITY_REGENERATOR);
            setSkillSlot(0, SKILL_HEAL_PULSE);
            setSkillSlot(1, SKILL_GIGA_DRAIN);
            break;
        
        case CRYSTAL:
            maxHP = CRYSTAL_HP;
            STR   = CRYSTAL_STR;
            VIT   = CRYSTAL_VIT;
            EXP   = CRYSTAL_EXP;
            mName = "　クリスタル　";
            setAbility(ABILITY_STURDY);
            setSkillSlot(0, SKILL_ICE_BEAM);
            setSkillSlot(1, SKILL_THUNDERBOLT);
            break;

        case GROSSPIDER:
            maxHP = GROSSPIDER_HP;
            STR   = GROSSPIDER_STR;
            VIT   = GROSSPIDER_VIT;
            EXP   = GROSSPIDER_EXP;
            mName = "グロスパイダー";
            setAbility(ABILITY_POISON_POINT);
            setSkillSlot(0, SKILL_SLUDGE_BOMB);
            setSkillSlot(1, SKILL_SLEEP_POWDER);
            break;

        case IRON:
            maxHP = IRON_HP;
            STR   = IRON_STR;
            VIT   = IRON_VIT;
            EXP   = IRON_EXP;
            mName = "　 アイアン　";
            setAbility(ABILITY_STURDY);
            setSkillSlot(0, SKILL_IRON_TAIL);
            setSkillSlot(1, SKILL_SLASH);
            break;
        
        case TATSU:
            maxHP = TATSU_HP;
            STR   = TATSU_STR;
            VIT   = TATSU_VIT;
            EXP   = TATSU_EXP;
            mName = "　　タ　ツ　　";
            setAbility(ABILITY_SNIPER);
            setSkillSlot(0, SKILL_DRAGON_BREATH);
            setSkillSlot(1, SKILL_FLAMETHROWER);
            break;
        
        case BALL:
            maxHP = BALL_HP;
            STR   = BALL_STR;
            VIT   = BALL_VIT;
            EXP   = BALL_EXP;
            mName = "　　ボール　　";
            setAbility(ABILITY_VITAL_SPIRIT);
            setSkillSlot(0, SKILL_THUNDERBOLT);
            setSkillSlot(1, SKILL_AGILITY);
            break;

        case ENEMY_TYPE_NUMBER: break;
    }
    mBox.x = 0;
    mBox.y = 0;
    mState = SEARCH;
    mDir = DOWN;
    mCategory = ENEMY;
    nowHP = maxHP;
}

Enemy::Enemy(int _x, int _y, int _maxHP, int _STR, int _VIT, int _id)
    : Character(_x, _y, _maxHP, _STR, _VIT, SEARCH, DOWN, ENEMY, "　オリジナル　")
    , ID(_id), EXP(DEKA_EXP), elapsedTurn(0), enemy_type(DEKA), mIsBoss(false)
{
}

Enemy::Enemy(ENEMY_TYPE _enemy_type, int _id, int _floor)
    : Enemy(_enemy_type, _id)
{
    (void)_floor;
    mIsBoss = true;
    maxHP *= BOSS_HP_MULTIPLIER;
    nowHP = maxHP;
    STR *= BOSS_STR_MULTIPLIER;
    EXP *= 5;
}

Enemy::~Enemy()
{
    route.clear();
    route.shrink_to_fit();
}

void Enemy::walk(const std::vector<class Tile>& _tiles, class Character& _player, const std::vector<class Enemy>& _otherEnemies, const std::vector<class Partner>* _partners)
{
    std::vector<Character> otherCharacters;
    if (_player.getState() != DEAD)
    {
        otherCharacters.push_back(static_cast<Character>(_player));
    }
    if (_partners != nullptr)
    {
        for (const auto& partner : *_partners)
        {
            if (partner.getState() != DEAD)
            {
                otherCharacters.push_back(static_cast<Character>(partner));
            }
        }
    }
    for (const auto& enemy : _otherEnemies)
    {
        if (enemy.getState() == DEAD || enemy.getDataPos() == getDataPos())
            continue;

        otherCharacters.push_back(static_cast<Character>(enemy));
    }

    bool touched = moveTo(nextPos, _tiles, otherCharacters);
    if (touched)
    {
        elapsedTurn = ENEMY_SEARCH_INTERVAL + 1;
    }

    if (onTileCenter() && (mState == SEARCH || !canPursue()))
    {
        if (!route.empty())
        {
            nextPos = route[0];
            route.pop_front();
        }
        elapsedTurn++;
    }
}

void Enemy::walkTo(Ivec2 _destination, const std::vector<class Tile>& _tiles, class Character& _player, const std::vector<class Enemy>& _otherEnemies)
{
    _destination.x = _destination.x / TILE_W;
    _destination.y = _destination.y / TILE_H;

    nextPos = _destination;

    walk(_tiles, _player, _otherEnemies);
}

void Enemy::setGoal(CELL_TYPE _dungeon[FLOOR_H][FLOOR_W], Ivec2 _goal)
{
    if (_goal.x >= FLOOR_W || _goal.y >= FLOOR_H || _goal.x < 0 || _goal.y < 0)
    {
        SDL_Log("Goal position error");
        return;
    }
    goal = _goal;
    route.clear();

    route = AStar::AStar(_dungeon, getDataPos(), goal);
    if (!route.empty())
    {
        route.pop_front(); // 現在地をポップ
    }

    if (route.empty())
    {
        return;
    }

    nextPos = route.at(0);
    route.pop_front();
    elapsedTurn = 0;
}

std::string Enemy::attack(Character& _opponent)
{
    if (!onTileCenter())
    {
        return "";
    }
    
    elapsedTurn++;
    return Character::attack(_opponent);
}

bool Enemy::find(Character _opponent)
{
    if (!onTileCenter())
        return false;

    return (getDataPos().manhattan(_opponent.getDataPos()) <= ENEMY_FIND_RANGE);
}

bool Enemy::mustUpdateRoute()
{
    if (!onTileCenter())
        return false;

    bool result = ((static_cast<int>(route.size()) < 1) || (elapsedTurn > ENEMY_SEARCH_INTERVAL));

    if (result)
    {
        routeClear();
    }
    return result;
}

bool Enemy::changeState(Character _opponent)
{
    if (!onTileCenter())
        return false;

    if (nowHP <= 0)
    {
        setState(DEAD);
        routeClear();
        return true;
    }
    else if (find(_opponent) && mState != FOUND)
    {
        setState(FOUND);
        routeClear();
        return true;
    }
    else if (!find(_opponent) && mState != SEARCH)
    {
        setState(SEARCH);
        routeClear();
        return false;
    }

    return false;
}
