#include "GenerateDungeon/Character.h"

#include <random>

extern SDL_Renderer *gRenderer;
extern std::mt19937 random_engine;
extern std::uniform_int_distribution<int> random_num;

LTexture Character::mCharTexture = LTexture();
Character::Character()
    : mAnimFrame(0), receivingDamage(false), mName("キャラクター"), mSpecialCooldown(0)
{
    sprile_clips.resize(ANIMATION_FRAMES * static_cast<int>(NO_DIRECTION), {0, 0, 0, 0});
    mSkillIds.fill(SKILL_NONE);
    mSkillCooldowns.fill(0);
}

Character::Character(int _x, int _y, int _maxHP, int _STR, int _VIT, STATE _state, DIRECTION _dir, CHAR_CATEGORY _category, std::string _name)
    : isMoved(false), nowHP(_maxHP), maxHP(_maxHP), STR(_STR), VIT(_VIT), mState(_state), mDir(_dir), mCategory(_category)
    , mBox({(_x != 0 ? _x : TILE_W * 2), (_y != 0 ? _y : TILE_H * 2), SPRITE_CHAR_WIDTH, SPRITE_CHAR_HEIGHT})
    , mAnimFrame(0), receivingDamage(false), mName(_name), mSpecialCooldown(0)
{
    mSkillIds.fill(SKILL_NONE);
    mSkillCooldowns.fill(0);
}

Character::~Character()
{
    sprile_clips.clear();
    sprile_clips.shrink_to_fit();
}

bool Character::move(const std::vector<Tile>& _tiles, const std::vector<Character>& _otherCharacters)
{
    Ivec2 front = getDataPos();
    switch (mDir)
    {
        case LEFT:  front.x--;  break;
        case RIGHT: front.x++;  break;
        case UP:    front.y--;  break;
        case DOWN:  front.y++;  break;
        default: break;
    }
    if(onTileCenter() && collided(_tiles, front, _otherCharacters))
    {

        // SDL_Log("移動先に障害物あり");

        return true;
    }

    // SDL_Log("移動先に障害物無し");

    // 次のマス目につくまで前フレームの移動を継続
    switch (mDir)
    {
    case LEFT:

        // if(onTileCenter())
        //     SDL_Log("move: 左に移動");

        mBox.x -= CHAR_VEL;
        if(mBox.y % TILE_H != TILE_H / 4)
        {

            // SDL_Log("上下位置調整");

            mBox.y += (TILE_H / 4) - (mBox.y % TILE_H);
        }
        break;
    case RIGHT:

        // if(onTileCenter())
        //     SDL_Log("move: 右に移動");

        mBox.x += CHAR_VEL;
        if(mBox.y % TILE_H != TILE_H / 4)
        {

            // SDL_Log("上下位置調整");

            mBox.y += (TILE_H / 4) - (mBox.y % TILE_H);
        }
        break;
    case UP:

        // if(onTileCenter())
        //     SDL_Log("move: 上に移動");

        mBox.y -= CHAR_VEL;
        if(mBox.x % TILE_W != TILE_W / 4)
        {

            // SDL_Log("左右位置調整");

            mBox.x += (TILE_W / 4) - (mBox.x % TILE_W);
        }
        break;
    case DOWN:

        // if(onTileCenter())
        //     SDL_Log("move: 下に移動");

        mBox.y += CHAR_VEL;
        if(mBox.x % TILE_W != TILE_W / 4)
        {

            // SDL_Log("左右位置調整");

            mBox.x += (TILE_W / 4) - (mBox.x % TILE_W);
        }
        break;
    case NO_DIRECTION:
        break;
    }
    return false;
}

bool Character::moveTo(Ivec2 _destination, const std::vector<Tile>& _tiles, const std::vector<Character>& _otherCharacters)
{
    if(_destination.x < getDataPos().x)
    {
        mDir = LEFT;
    }
    else if(_destination.x > getDataPos().x)
    {
        mDir = RIGHT;
    }
    else if(_destination.y < getDataPos().y)
    {
        mDir = UP;
    }
    else if(_destination.y > getDataPos().y)
    {
        mDir = DOWN;
    }
    else if(onTileCenter())
    {
        return false;
    }

    // SDL_Log("moveTo: 行き先(%d, %d)、現在地（%d, %d)", _destination.x, _destination.y, getDataPos().x, getDataPos().y);

    return move(_tiles, _otherCharacters);
}

DIRECTION Character::adjacent(const Character& _opponent)
{
    if(!onTileCenter())
        return NO_DIRECTION;

    if( (mBox.x == _opponent.mBox.x) && (mBox.y - TILE_H == _opponent.mBox.y) )
    {
        mDir = UP;

        // SDL_Log("adjacent: キャラに隣接（上）");

        return mDir;
    }

    if( (mBox.x == _opponent.mBox.x) && (mBox.y + TILE_H == _opponent.mBox.y) )
    {
        mDir = DOWN;

        // SDL_Log("adjacent: キャラに隣接（下）");

        return mDir;
    }

    if( (mBox.x - TILE_W == _opponent.mBox.x) && (mBox.y == _opponent.mBox.y) )
    {
        mDir = LEFT;

        // SDL_Log("adjacent: キャラに隣接（左）");

        return mDir;
    }

    if( (mBox.x + TILE_W == _opponent.mBox.x) && (mBox.y == _opponent.mBox.y) )
    {
        mDir = RIGHT;

        // SDL_Log("adjacent: キャラに隣接（右）");

        return mDir;
    }
    return NO_DIRECTION;
}

DIRECTION Character::adjacent(const std::vector<Character>& _opponents)
{
    for(const auto& oppo : _opponents)
    {
        DIRECTION dir = adjacent(oppo);
        if(dir != NO_DIRECTION)
        {
            return dir;
        }
    }
    return NO_DIRECTION;
}

std::string Character::attack(Character &_opponent)
{
    if (!onTileCenter())
    {
        return "";
    }

    int damage = STR - (_opponent.getVIT() / 2);
    if (damage <= 0)
    {
        damage = 1;
    }

    std::uniform_real_distribution<double> variance(DAMAGE_VARIANCE_MIN, DAMAGE_VARIANCE_MAX);
    double multiplier = variance(random_engine);
    int finalDamage = std::max(1, static_cast<int>(damage * multiplier));

    bool crit = isCriticalHit();
    if (crit)
    {
        finalDamage = static_cast<int>(finalDamage * CRIT_DAMAGE_MULTIPLIER);
    }

    _opponent.receiveDamage(finalDamage + (_opponent.getVIT() / 2));

    std::string log = mName + "は " + _opponent.getName() + "に ";
    if (crit)
    {
        log += "会心の一撃！ ";
    }
    log += std::to_string(finalDamage) + "のダメージを与えた！";
    return log;
}

std::string Character::receiveDamage(int _damage)
{
    receivingDamage = true;
    if (isDeepAsleep()) { wakeUp(); }

    _damage -= (VIT / 2);
    if (_damage <= 0)
        _damage = 1;
    nowHP -= _damage;
    if (nowHP <= 0)
    {
        nowHP = 0;
        mState = DEAD;
    }
    std::string log = mName + "は" + std::to_string(_damage);
    if(mState == DEAD)
    {
        log += "ダメージを受けて倒れた";
    }
    else
    {
        log += "ダメージを受けた";
    }
    return log;
}

void Character::healed(int _heal_val)
{
    nowHP += _heal_val;
    if (nowHP > maxHP)
        nowHP = maxHP;
}

void Character::setImagePos(Ivec2 _image_pos)
{

    // SDL_Log("setImagePos: (%d, %d)", _image_pos.x / TILE_W, _image_pos.y / TILE_H);

    mBox.x = _image_pos.x;
    mBox.y = _image_pos.y;
}

void Character::setDataPos(Ivec2 _data_pos)
{

    // SDL_Log("setDataPos: (%d, %d)", _data_pos.x, _data_pos.y);

    mBox.x = _data_pos.x * TILE_W + TILE_W / 4;
    mBox.y = _data_pos.y * TILE_H + TILE_H / 4;
}

void Character::setState(STATE _state)
{
    mState = _state;
}

void Character::setDir(DIRECTION _dir)
{
    mDir = _dir;
}

void Character::setCamera(SDL_Rect &_camera)
{
    // Center the _camera over the player
    _camera.x = (mBox.x + SPRITE_CHAR_WIDTH / 2) - SCREEN_WIDTH / 2;
    _camera.y = (mBox.y + SPRITE_CHAR_HEIGHT / 2) - SCREEN_HEIGHT / 2;

    // Keep the _camera in bounds
    if (_camera.x < 0)
    {
        _camera.x = 0;
    }
    if (_camera.y < 0)
    {
        _camera.y = 0;
    }
    if (_camera.x > LEVEL_WIDTH - _camera.w)
    {
        _camera.x = LEVEL_WIDTH - _camera.w;
    }
    if (_camera.y > LEVEL_HEIGHT - _camera.h)
    {
        _camera.y = LEVEL_HEIGHT - _camera.h;
    }
}

void Character::render(SDL_Rect &_camera)
{
    const int HP_BAR_H = 5;
    SDL_Rect hp_bar_frame = {
        mBox.x - _camera.x, 
        mBox.y - _camera.y - HP_BAR_H, 
        SPRITE_CHAR_WIDTH, 
        HP_BAR_H};
    SDL_Rect hp_bar = {
        mBox.x - _camera.x, 
        mBox.y - _camera.y - HP_BAR_H, 
        SPRITE_CHAR_WIDTH * nowHP / maxHP, 
        HP_BAR_H};

    // HPのフレームを表示
    SDL_SetRenderDrawColor(gRenderer, 100, 100, 100, 255);
    SDL_RenderFillRect(gRenderer, &hp_bar_frame);
    
    // HPを表示
    SDL_SetRenderDrawColor(gRenderer, 5, 255, 0, 255);
    SDL_RenderFillRect(gRenderer, &hp_bar);

    int c_sprite_num = (static_cast<int>(mDir) * ANIMATION_FRAMES);
    if(isMoved)
    {
        mAnimFrame++;
        if(mAnimFrame >= ANIMATION_FRAMES * FPS / ANIM_SPEED)
        {
            mAnimFrame = 0;
        }
        c_sprite_num += (mAnimFrame * ANIM_SPEED / FPS);
    }
    else
    {
        mAnimFrame = 0;
    }
    // キャラクターを表示
    mCharTexture.render(mBox.x - _camera.x, mBox.y - _camera.y, &sprile_clips[c_sprite_num], receivingDamage);
    receivingDamage = false;  
}

Ivec2 Character::getFrontDataPos()
{
    switch(mDir)
    {
        case LEFT:  return getDataPos() + Ivec2( -1,  0); break;
        case RIGHT: return getDataPos() + Ivec2(  1,  0); break;
        case UP:    return getDataPos() + Ivec2(  0, -1); break;
        case DOWN:  return getDataPos() + Ivec2(  0,  1); break;
        case NO_DIRECTION: break;
    }
    return getDataPos();
}

bool Character::onTileCenter()
{
    if ( ( ( mBox.x % TILE_W ) == ( TILE_W / 4 ) )
      && ( ( mBox.y % TILE_H )  == ( TILE_H / 4 ) ) )
    {
        return true;
    }
    return false;
}

bool Character::collided(const std::vector<Tile>& _tiles, Ivec2 _data_pos, const std::vector<class Character>& _otherCharacters)
{
    return (mapOver() || touchWall(_tiles, _data_pos) || touchChars(_otherCharacters, _data_pos));
}

bool Character::touchWall(const std::vector<Tile>& _tiles, Ivec2 _data_pos)
{
    for (const auto& _tile : _tiles)
    {
        // 壁でなければスキップ
        if ((_tile.getType() == FLOOR) || (_tile.getType() == AISLE) || (_tile.getType() == STEP))
        {
            continue;
        }
        // 壁ならtrueを返す
        if (_data_pos.x == (_tile.getBox().x / TILE_W)
         && _data_pos.y == (_tile.getBox().y / TILE_H))
        {

            // SDL_Log("touchWall: 壁に接触");

            return true;
        }
    }

    return false;
}

bool Character::touchChars(const std::vector<Character>& _otherCharacters, Ivec2 _data_pos)
{
    for(const auto& _otherCharacter : _otherCharacters)
    {
        if( touchChar(_otherCharacter, _data_pos) )
        {
            return true;
        }
    }
    return false;
}

bool Character::touchChar(const Character& _otherCharacter, Ivec2 _data_pos)
{
    try
    {
        if( (_data_pos == _otherCharacter.getDataPos()) )
        {
            // SDL_Log("touchChar: キャラクターに接触");
            return true;
        }
    } catch (const std::exception& e) {
        std::cout << e.what() << std::endl;
    }
    return false;
}

bool Character::mapOver()
{
    if( (getDataPos().x < 0) || (getDataPos().x >= FLOOR_W)
     || (getDataPos().y < 0) || (getDataPos().y >= FLOOR_H))
    {

        // SDL_Log("mapOver: 範囲外");

        return true;
    }
    else
        return false;
}

// 会心の一撃判定
bool Character::isCriticalHit()
{
    int roll = random_num(random_engine) % CRIT_DENOMINATOR;
    return (roll < CRIT_NUMERATOR);
}

// 必殺技のクールダウンを1ターン減らす
void Character::tickSpecialCooldown()
{
    if (mSpecialCooldown > 0)
        mSpecialCooldown--;
    if (mRecoveryGuard > 0)
        mRecoveryGuard--;

    for (int& cd : mSkillCooldowns)
    {
        if (cd > 0)
            cd--;
    }
}

void Character::setSkillSlot(int _slot, SKILL_ID _skillId)
{
    if (_slot < 0 || _slot >= SKILL_SLOT_COUNT)
        return;

    mSkillIds[_slot] = _skillId;
    mSkillCooldowns[_slot] = 0;
}

SKILL_ID Character::getSkillSlot(int _slot) const
{
    if (_slot < 0 || _slot >= SKILL_SLOT_COUNT)
        return SKILL_NONE;

    return mSkillIds[_slot];
}

int Character::getSkillCooldown(int _slot) const
{
    if (_slot < 0 || _slot >= SKILL_SLOT_COUNT)
        return 0;

    return mSkillCooldowns[_slot];
}

void Character::setSkillCooldown(int _slot, int _turns)
{
    if (_slot < 0 || _slot >= SKILL_SLOT_COUNT)
        return;

    mSkillCooldowns[_slot] = (_turns > 0) ? _turns : 0;
}

bool Character::canUseSkillSlot(int _slot) const
{
    if (_slot < 0 || _slot >= SKILL_SLOT_COUNT)
        return false;

    return (mSkillIds[_slot] != SKILL_NONE) && (mSkillCooldowns[_slot] <= 0);
}

bool Character::applyStun(int _turns)
{
    if (isGuardedFromLock())
    {
        return false;
    }
    if (_turns > mStunnedTurns)
    {
        mStunnedTurns = _turns;
        mAilment = STATUS_AILMENT::STUNNED;
    }
    return true;
}

void Character::applyPetrify(int _turns)
{
    if (_turns > mStunnedTurns)
    {
        mStunnedTurns = _turns;
    }
    if (_turns > 0)
    {
        mAilment = STATUS_AILMENT::PETRIFIED;
    }
}

bool Character::consumeStun()
{
    if (mStunnedTurns > 0)
    {
        mStunnedTurns--;
        if (mStunnedTurns == 0)
        {
            mAilment = STATUS_AILMENT::NONE;
            mRecoveryGuard = RECOVERY_GUARD_TURNS;
        }
        return true;
    }
    return false;
}

void Character::applySpeedBoost(int _turns)
{
    if (_turns > mSpeedBoostTurns)
    {
        mSpeedBoostTurns = _turns;
    }
}

void Character::tickSpeedBoost()
{
    if (mSpeedBoostTurns > 0)
    {
        mSpeedBoostTurns--;
    }
}

bool Character::applySleep(int _turns)
{
    if (mAbility == ABILITY_NIGHT_WATCH || isGuardedFromLock())
    {
        return false;
    }
    if (_turns > mSleepTurns)
    {
        mSleepTurns = _turns;
    }
    return true;
}

bool Character::consumeSleep()
{
    if (mSleepTurns > 0)
    {
        mSleepTurns--;
        if (mSleepTurns == 0)
        {
            mRecoveryGuard = RECOVERY_GUARD_TURNS;
        }
        return true;
    }
    return false;
}

void Character::applyPoison(int _turns)
{
    if (mAbility == ABILITY_CLEAN_BLOOD)
    {
        return;
    }
    if (_turns > mPoisonTurns)
    {
        mPoisonTurns = _turns;
    }
}

bool Character::tickPoison()
{
    if (mPoisonTurns > 0)
    {
        mPoisonTurns--;
        return true;
    }
    return false;
}

void Character::clearStatusConditions()
{
    mStunnedTurns = 0;
    mSleepTurns = 0;
    mPoisonTurns = 0;
    mAilment = STATUS_AILMENT::NONE;
    mSpeedBoostTurns = 0;
    mRecoveryGuard = 0;
}

int Character::applyDirectDamage(int _amount, bool _flash)
{
    if (_amount <= 0 || mState == DEAD)
    {
        return 0;
    }
    if (_flash)
    {
        receivingDamage = true;
    }
    if (isDeepAsleep()) { wakeUp(); }
    const int prevHp = nowHP;
    nowHP -= _amount;
    if (nowHP <= 0)
    {
        nowHP = 0;
        mState = DEAD;
    }
    return prevHp - nowHP;
}

void Character::setNowHP(int _hp)
{
    if (_hp < 0)
        _hp = 0;
    if (_hp > maxHP)
        _hp = maxHP;
    nowHP = _hp;
}
