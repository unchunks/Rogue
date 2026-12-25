#pragma once

#include <iostream>
#include <deque>
#include <string>
#include <vector>
#include "../../Ivec2.h"

#include "AStar.h"
#include "Character.h"
#include "ChargeShape.h"
#include "Const.h"
#include "Enum.h"

/// @brief 影の種別ごとの定義
struct EnemySpec
{
    ENEMY_TYPE type = DEKA;
    std::string name;
    int hp = 1;
    int str = 1;
    int vit = 1;
    int exp = 0;
    ABILITY_TYPE ability = ABILITY_NONE;
    SKILL_ID skill1 = SKILL_NONE;
    SKILL_ID skill2 = SKILL_NONE;
    bool pursues = false;                   // 見つけた相手を追いかけるか
    std::string note;                       // 灯守の手帳に書かれる説明
    std::string chargeName = {};                 // ボスの大技の名前
    SKILL_ID chargeSkill = SKILL_NONE;      // ボスの大技の見た目に使う灯技
};

/// @brief 名うての影が持つ特別な力
enum class ELITE_TRAIT
{
    NONE,
    HARD,       // 岩肌の
    SWIFT,      // 疾風の
    THORN,      // いばらの
    VENOM,      // 毒まといの
    SPARK,      // 雷まといの
    KEEN,       // 千里眼の
    REAPER,     // 灯狩りの
    BLAZE,      // 燃えさかる
    COUNT
};

struct EliteSpec
{
    ELITE_TRAIT trait = ELITE_TRAIT::NONE;
    std::string title;
    ABILITY_TYPE ability = ABILITY_NONE;
    std::string warning;    // 現れたときの言葉
};

class Enemy : public Character
{
public:
    Enemy(const Enemy& other);
    Enemy& operator=(const Enemy& other);
    Enemy(ENEMY_TYPE _enemy_type, int _id);
    Enemy(int _x, int _y, int _maxHP, int _STR, int _VIT, int _id);
    /// @brief 種別ごとの定義を返す
    static const EnemySpec& GetSpec(ENEMY_TYPE _type);
    static bool IsBossType(ENEMY_TYPE _type) {return _type >= ENEMY_NORMAL_NUMBER && _type < ENEMY_TYPE_NUMBER;}

    static const EliteSpec& GetEliteSpec(ELITE_TRAIT _trait);
    /// @brief 名うての影にする。二つ名が付き、ほかの影より手ごわくなる
    void promote(ELITE_TRAIT _trait);
    bool isElite() const {return mElite != ELITE_TRAIT::NONE;}

    /// @brief 迷宮の深さに応じて能力を強化する（0 で変化なし）
    void applyThreat(int _level);
    ~Enemy();

    void walk(const std::vector<class Tile>& _tiles, class Character& _player, const std::vector<class Enemy>& _otherEnemies, const std::vector<class Partner>* _partners = nullptr);
    void walkTo(Ivec2 _destination, const std::vector<class Tile>& _tiles, class Character& _player, const std::vector<class Enemy>& _otherEnemies);
    
    /// @brief 目的地を設定し、ルートを検索
    /// @param dungeon データ系のマップ情報
    /// @param _goal データ系の目的地の座標
    void setGoal(CELL_TYPE dungeon[FLOOR_H][FLOOR_W], Ivec2 _goal);

    std::string attack(class Character& _opponent) override;
    bool find(class Character _opponent);
    bool mustUpdateRoute();
    bool changeState(class Character _opponent);

    void routeClear() {route.clear(); elapsedTurn = ENEMY_SEARCH_INTERVAL + 1;}

    int getRouteSize() {return static_cast<int>(route.size());}
    int getElapsedTurn() {return elapsedTurn;}
    ENEMY_TYPE getEnemyType() const {return enemy_type;}
    bool isBoss() const {return mIsBoss;}
    bool canPursue() const {return isElite() || GetSpec(enemy_type).pursues;}
    /// @brief 相手に気づく距離を増減する（夜模様による）
    void setSightBonus(int _tiles) {mSightBonus = _tiles;}

    // ボスの大技（1ターン溜めてから周囲へ放つ）
    bool isCharging() const {return mIsCharging;}
    int getChargeTimer() const {return mChargeTimer;}
    void setCharging(bool _charging);
    /// @brief 溜めている大技の形。HPが半分以下になると変わる
    CHARGE_SHAPE getChargeShape() const {return mChargeShape;}
    /// @brief 溜めている大技が、そのマスに届くか
    bool chargeHits(Ivec2 _tile) const {return chargeShapeHits(mChargeShape, _tile - getDataPos());}
    void tickChargeTimer() {mChargeTimer++;}

    int ID = 0;
    int EXP = 0;

private:
    std::deque<Ivec2> route;
    Ivec2 goal;
    Ivec2 nextPos;
    int elapsedTurn;
    ENEMY_TYPE enemy_type;
    bool mIsBoss = false;
    bool mIsCharging = false;
    int mChargeTimer = 0;
    int mChargeCount = 0;
    CHARGE_SHAPE mChargeShape = CHARGE_SHAPE::SQUARE;
    int mSightBonus = 0;
    ELITE_TRAIT mElite = ELITE_TRAIT::NONE;
};
