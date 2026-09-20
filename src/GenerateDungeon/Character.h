#pragma once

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

class Character
{
public:
    Character();
<<<<<<< HEAD
    Character(int _x, int _y, int _maxHP, int _STR, int _VIT, STATE _state, DIRECTION _dir, CHAR_CATEGORY _category, std::string _name);
    ~Character();

    DIRECTION adjacent(const class Character& _opponent);
DIRECTION adjacent(const std::vector<class Character>& _opponents);
=======
    Character(int _x, int _y, int _maxHP, int _STR, int _VIT, STATE _state, DIRECTION _dir, CHAR_TYPE _type, std::string _name);
    ~Character();

    DIRECTION adjacent(const class Character& _opponent);
	DIRECTION adjacent(const std::vector<class Character>& _opponents);
>>>>>>> unchunks/Rogueをポケダンに
    virtual std::string attack(class Character& _opponent);
    std::string receiveDamage(int _damage);
    void healed(int _heal_val);

<<<<<<< HEAD
    /// @brief 時の救助隊仕様: 会心の一撃判定
    /// @return 会心ならtrue
    bool isCriticalHit();

    /// @brief 時の救助隊仕様: 必殺技のクールダウンを1ターン減らす
    void tickSpecialCooldown();

    /// @brief 時の救助隊仕様: 必殺技が使えるか
    bool canUseSpecial() const { return mSpecialCooldown <= 0; }

    /// @brief 時の救助隊仕様: 必殺技のクールダウンを返す
    int getSpecialCooldown() const { return mSpecialCooldown; }

=======
>>>>>>> unchunks/Rogueをポケダンに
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
<<<<<<< HEAD
    CHAR_CATEGORY getType() const {return mCategory;}
=======
    CHAR_TYPE getType() const {return mType;}
>>>>>>> unchunks/Rogueをポケダンに
    std::string getName() const {return mName;}

    /// @brief 画像系座標を返す
    Ivec2 getImagePos() const {return Ivec2(mBox.x, mBox.y);}

<<<<<<< HEAD
/// @brief データ系座標を返す
    Ivec2 getDataPos() const {return Ivec2(static_cast<int>(mBox.x / TILE_W), static_cast<int>(mBox.y / TILE_H));}

/// @brief 前方の座標を返す
    /// @return NO_DIRECTIONの場合は現在地を返す
Ivec2 getFrontDataPos();
=======
	/// @brief データ系座標を返す
    Ivec2 getDataPos() const {return Ivec2(static_cast<int>(mBox.x / TILE_W), static_cast<int>(mBox.y / TILE_H));}

	/// @brief 前方の座標を返す
    /// @return NO_DIRECTIONの場合は現在地を返す
	Ivec2 getFrontDataPos();
>>>>>>> unchunks/Rogueをポケダンに
    bool onTileCenter();

    /// @brief 向いている方向に移動。当たり判定も含む
    /// @param _tiles 当たり判定用の全タイルの配列
<<<<<<< HEAD
    bool move(std::vector<class Tile> _tiles, const std::vector<class Character>& _otherCharacters);
    
    /// @brief 向いている方向に移動。当たり判定も含む
    /// @param _destination 移動先のデータ系座標
    /// @param _tiles 当たり判定用の全タイルの配列
    bool moveTo(Ivec2 _destination, std::vector<Tile> _tiles, const std::vector<Character>& _otherCharacters);
    void setCamera(SDL_Rect& _camera);
    void render(SDL_Rect& _camera);
    bool collided(std::vector<Tile> _tiles, Ivec2 _data_pos, std::vector<class Character> _otherCharacters);
=======
    bool move(const std::vector<class Tile>& _tiles, const std::vector<class Character>& _otherCharacters);

    /// @brief 向いている方向に移動。当たり判定も含む
    /// @param _destination 移動先のデータ系座標
    /// @param _tiles 当たり判定用の全タイルの配列
    bool moveTo(Ivec2 _destination, const std::vector<Tile>& _tiles, const std::vector<Character>& _otherCharacters);
    void setCamera(SDL_Rect& _camera);
    void render(SDL_Rect& _camera);
    bool collided(const std::vector<Tile>& _tiles, Ivec2 _data_pos, const std::vector<class Character>& _otherCharacters);
>>>>>>> unchunks/Rogueをポケダンに

    static LTexture mCharTexture;
    // LTexture mCharTexture;

    std::vector<SDL_Rect> sprile_clips;

    bool isMoved;

protected:
    /// @brief 矩形とタイルの衝突判定
    /// @param _tiles 全タイルの配列
    /// @param _data_pos 対象のデータ系座標
<<<<<<< HEAD
    bool touchWall(std::vector<Tile> _tiles, Ivec2 _data_pos);

    /// @brief キャラとキャラの衝突判定
    /// @param _otherCharacters 
    /// @param _data_pos 
=======
    bool touchWall(const std::vector<Tile>& _tiles, Ivec2 _data_pos);

    /// @brief キャラとキャラの衝突判定
    /// @param _otherCharacters
    /// @param _data_pos
>>>>>>> unchunks/Rogueをポケダンに
    /// @return 当たっていたらtrue
    bool touchChars(const std::vector<class Character>& _otherCharacters, Ivec2 _data_pos);

    /// @brief キャラとキャラの衝突判定
<<<<<<< HEAD
    /// @param _otherCharacter 
    /// @param _data_pos 
=======
    /// @param _otherCharacter
    /// @param _data_pos
>>>>>>> unchunks/Rogueをポケダンに
    /// @return 当たっていたらtrue
    bool touchChar(const class Character & _otherCharacter, Ivec2 _data_pos);

    /// @brief マップ外か判定
    /// @return マップ外だったらtrue
    bool mapOver();

    int nowHP;
    int maxHP, STR, VIT;
    STATE mState;
    DIRECTION mDir;
<<<<<<< HEAD
    CHAR_CATEGORY mCategory;

    //プレイヤーの衝突判定
    SDL_Rect mBox;
    int x, y;
=======
    CHAR_TYPE mType;

    //プレイヤーの衝突判定
    SDL_Rect mBox;
>>>>>>> unchunks/Rogueをポケダンに

    int mAnimFrame;
    bool receivingDamage;
    std::string mName;
<<<<<<< HEAD

    // 時の救助隊仕様: 必殺技クールダウン
    int mSpecialCooldown;
};
=======
};
>>>>>>> unchunks/Rogueをポケダンに
