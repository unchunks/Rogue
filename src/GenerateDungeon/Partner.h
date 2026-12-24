#pragma once

#include <string>
#include <vector>

#include <SDL.h>

#include "Gameplay/Party/PartyTypes.h"
#include "GenerateDungeon/Character.h"
#include "GenerateDungeon/Const.h"
#include "GenerateDungeon/Enum.h"

/// @brief 種族ごとの基本パラメータ定義
struct PartnerSpeciesInfo
{
    PARTNER_SPECIES species = SPECIES_THUNDER_OWL;
    std::string name;
    int baseHP = 90;
    int baseSTR = 18;
    int baseVIT = 16;
    ABILITY_TYPE ability = ABILITY_NONE;
    SKILL_ID skill1 = SKILL_LANTERN_BASH;
    SKILL_ID skill2 = SKILL_NONE;
    SDL_Color tint{255, 255, 255, 255};
    std::string kind;   // 種族の呼び名
    std::string note;   // 灯守の手帳に書かれる説明
};

/// @brief 灯守に同行する仲間（味方キャラクター）
class Partner : public Character
{
public:
    Partner();
    Partner(PARTNER_SPECIES _species, int _level, int _x = 0, int _y = 0);
    explicit Partner(const RosterMember& _member, int _rosterIndex = -1);

    /// @brief 種族IDに対応する定義情報を返す
    static const PartnerSpeciesInfo& GetSpeciesInfo(PARTNER_SPECIES _species);

    /// @brief 迷い子名から種族IDを推定する
    /// @brief 名前、または種族の呼び名から種族を引く
    static PARTNER_SPECIES SpeciesFromName(const std::string& _name);

    /// @brief レベルに応じたステータスを計算する
    static int ComputeMaxHP(PARTNER_SPECIES _species, int _level);
    static int ComputeSTR(PARTNER_SPECIES _species, int _level);
    static int ComputeVIT(PARTNER_SPECIES _species, int _level);

    /// @brief 工房の強化「おそろいの鈴」による能力の上乗せ（%）
    void applyBond(int _percent);

    /// @brief フロア開始時の状態リセット（HPと戦闘不能状態は維持）
    void resetForNewFloor();

    /// @brief スプライトと味方HPバーを描画する（戦闘不能時は描画しない）
    void render(SDL_Rect& _camera);

    PARTNER_SPECIES getSpecies() const { return mSpecies; }
    int getLevel() const { return mLevel; }
    int getExp() const { return mExp; }
    int getRosterIndex() const { return mRosterIndex; }
    SDL_Color getTintColor() const { return mTintColor; }

    void setSwappedThisTurn(bool _val) { mSwappedThisTurn = _val; }
    bool wasSwappedThisTurn() const { return mSwappedThisTurn; }

    void markFaintLogged() { mFaintLogged = true; }
    bool hasLoggedFaint() const { return mFaintLogged; }

private:
    PARTNER_SPECIES mSpecies = SPECIES_THUNDER_OWL;
    int mLevel = 1;
    int mExp = 0;
    int mRosterIndex = -1;
    SDL_Color mTintColor{255, 235, 95, 255};
    bool mSwappedThisTurn = false;
    bool mFaintLogged = false;
};
