#pragma once

#include <array>
#include <vector>
#include <cstdlib>
#include <string>
#include "../../Ivec2.h"

#include "Enum.h"
#include "Tile.h"
#include "Const.h"

enum STATE {
    // プレイヤー
    ALIVE,
    // 敵キャラ
    SEARCH,
    FOUND,
    ESCAPE,
    // どちらも
    DEAD
};

/// @brief もらい火による戦いの力の上乗せ（%）
struct FlameBoost
{
    int strike = 0;     // ふつうの攻撃
    int skill = 0;      // 灯技
    int guard = 0;      // 受けるダメージを減らす
    int critical = 0;   // 会心の一撃の出やすさ
    int brink = 0;      // HPが半分以下のとき
};

class Character
{
public:
    Character();
    Character(int _x, int _y, int _maxHP, int _STR, int _VIT, STATE _state, DIRECTION _dir, CHAR_CATEGORY _category, std::string _name);
    ~Character();

    DIRECTION adjacent(const class Character& _opponent);
	DIRECTION adjacent(const std::vector<class Character>& _opponents);
    virtual std::string attack(class Character& _opponent);
    std::string receiveDamage(int _damage);
    void healed(int _heal_val);

    /// @brief 会心の一撃判定
    /// @return 会心ならtrue
    bool isCriticalHit();

    /// @brief 必殺技のクールダウンを1ターン減らす
    void tickSpecialCooldown();

    /// @brief 必殺技が使えるか
    bool canUseSpecial() const { return mSpecialCooldown <= 0; }

    /// @brief 必殺技のクールダウンを返す
    int getSpecialCooldown() const { return mSpecialCooldown; }

    // 灯技スロット（最大 SKILL_SLOT_COUNT 個）
    void setSkillSlot(int _slot, SKILL_ID _skillId);
    SKILL_ID getSkillSlot(int _slot) const;
    int getSkillCooldown(int _slot) const;
    void setSkillCooldown(int _slot, int _turns);
    bool canUseSkillSlot(int _slot) const;

    // 気質・状態異常
    void setAbility(ABILITY_TYPE _ability) { mAbility = _ability; }
    ABILITY_TYPE getAbility() const { return mAbility; }
    bool isEmberHeartUsed() const { return mEmberHeartUsed; }
    void markEmberHeartUsed() { mEmberHeartUsed = true; }
    void resetFloorAbilityState() { mEmberHeartUsed = false; }

    void setFlameBoost(const FlameBoost& _boost) { mFlameBoost = _boost; }
    const FlameBoost& getFlameBoost() const { return mFlameBoost; }

    bool isStunned() const { return mStunnedTurns > 0; }
    int getStunnedTurns() const { return mStunnedTurns; }
    STATUS_AILMENT getAilment() const { return (mStunnedTurns > 0) ? mAilment : STATUS_AILMENT::NONE; }
    /// @brief しびれさせる。灯守と仲間が踏みとどまったときは false
    bool applyStun(int _turns);
    void applyPetrify(int _turns);
    bool consumeStun();

    // はやて飴（2回行動バフ）
    void applySpeedBoost(int _turns);
    bool isSpeedBoosted() const { return mSpeedBoostTurns > 0; }
    int getSpeedBoostTurns() const { return mSpeedBoostTurns; }
    void tickSpeedBoost();

    // ワナによる状態異常（ねむり・どく）および直接ダメージ
    bool isSleeping() const { return mSleepTurns > 0; }
    int getSleepTurns() const { return mSleepTurns; }
    /// @brief ねむらせる。気質で防いだときと、灯守と仲間が踏みとどまったときは false
    bool applySleep(int _turns);
    /// @brief 打たれるまで起きない、深いねむりか
    bool isDeepAsleep() const { return mSleepTurns > DEEP_SLEEP_TURNS; }
    /// @brief ねむりから覚ます
    void wakeUp() { mSleepTurns = 0; }
    bool consumeSleep();

    bool isPoisoned() const { return mPoisonTurns > 0; }
    int getPoisonTurns() const { return mPoisonTurns; }
    void applyPoison(int _turns);
    bool tickPoison();

    /// @brief ねむりやしびれを重ねがけされない状態か（灯守と仲間だけ。続けて動けなくなるのを防ぐ）
    bool isGuardedFromLock() const { return mCategory != ENEMY && (mSleepTurns > 0 || mStunnedTurns > 0 || mRecoveryGuard > 0); }

    void clearStatusConditions();
    int applyDirectDamage(int _amount, bool _flash = false);

    void setNowHP(int _hp);
    void setReceivingDamage(bool _val = true) { receivingDamage = _val; }

    /// @brief 座標テレポート
    /// @param _image_pos 画像系座標
    void setImagePos(Ivec2 _image_pos);

    /// @brief 座標テレポート
    /// @param _data_pos データ系座標
    void setDataPos(Ivec2 _data_pos);
    void setState(STATE _state);
    void setDir(DIRECTION _dir);

    int getNowHP() const {return nowHP;}
    int getMaxHP() const {return maxHP;}
    int getSTR() const {return STR;}
    int getVIT() const {return VIT;}
    STATE getState() const {return mState;}
    DIRECTION getDir() const {return mDir;}
    CHAR_CATEGORY getType() const {return mCategory;}
    std::string getName() const {return mName;}

    /// @brief 画像系座標を返す
    Ivec2 getImagePos() const {return Ivec2(mBox.x, mBox.y);}

	/// @brief データ系座標を返す
    Ivec2 getDataPos() const {return Ivec2(static_cast<int>(mBox.x / TILE_W), static_cast<int>(mBox.y / TILE_H));}

	/// @brief 前方の座標を返す
    /// @return NO_DIRECTIONの場合は現在地を返す
	Ivec2 getFrontDataPos();
    bool onTileCenter();

    /// @brief 向いている方向に移動。当たり判定も含む
    /// @param _tiles 当たり判定用の全タイルの配列
    bool move(const std::vector<class Tile>& _tiles, const std::vector<class Character>& _otherCharacters);

    /// @brief 向いている方向に移動。当たり判定も含む
    /// @param _destination 移動先のデータ系座標
    /// @param _tiles 当たり判定用の全タイルの配列
    bool moveTo(Ivec2 _destination, const std::vector<Tile>& _tiles, const std::vector<Character>& _otherCharacters);
    void setCamera(SDL_Rect& _camera);
    void render(SDL_Rect& _camera);
    bool collided(const std::vector<Tile>& _tiles, Ivec2 _data_pos, const std::vector<class Character>& _otherCharacters);

    static LTexture mCharTexture;
    // LTexture mCharTexture;

    std::vector<SDL_Rect> sprile_clips;

    bool isMoved;

protected:
    /// @brief 矩形とタイルの衝突判定
    /// @param _tiles 全タイルの配列
    /// @param _data_pos 対象のデータ系座標
    bool touchWall(const std::vector<Tile>& _tiles, Ivec2 _data_pos);

    /// @brief キャラとキャラの衝突判定
    /// @param _otherCharacters
    /// @param _data_pos
    /// @return 当たっていたらtrue
    bool touchChars(const std::vector<class Character>& _otherCharacters, Ivec2 _data_pos);

    /// @brief キャラとキャラの衝突判定
    /// @param _otherCharacter
    /// @param _data_pos
    /// @return 当たっていたらtrue
    bool touchChar(const class Character & _otherCharacter, Ivec2 _data_pos);

    /// @brief マップ外か判定
    /// @return マップ外だったらtrue
    bool mapOver();

    int nowHP;
    int maxHP, STR, VIT;
    STATE mState;
    DIRECTION mDir;
    CHAR_CATEGORY mCategory;

    //プレイヤーの衝突判定
    SDL_Rect mBox;

    int mAnimFrame;
    bool receivingDamage;
    std::string mName;

    // 必殺技クールダウン
    int mSpecialCooldown = 0;

    // 灯技スロット・気質・状態異常
    std::array<SKILL_ID, SKILL_SLOT_COUNT> mSkillIds{};
    std::array<int, SKILL_SLOT_COUNT> mSkillCooldowns{};
    ABILITY_TYPE mAbility = ABILITY_NONE;
    bool mEmberHeartUsed = false;
    int mStunnedTurns = 0;
    int mSleepTurns = 0;
    int mPoisonTurns = 0;
    STATUS_AILMENT mAilment = STATUS_AILMENT::NONE;
    int mSpeedBoostTurns = 0;
    int mRecoveryGuard = 0; // 解けたあと、ねむりやしびれにかからない残りターン
    FlameBoost mFlameBoost;
};
