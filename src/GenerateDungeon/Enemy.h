#pragma once

#include <iostream>
#include <deque>
#include <string>
<<<<<<< HEAD
=======
#include <vector>
>>>>>>> unchunks/Rogueをポケダンに
#include "../../Ivec2.h"

#include "AStar.h"
#include "Character.h"
#include "Const.h"
#include "Enum.h"

class Enemy : public Character
{
public:
<<<<<<< HEAD
    Enemy(const Enemy& other) = default;
    Enemy(ENEMY_TYPE _enemy_type, int _id);
    Enemy(int _x, int _y, int _maxHP, int _STR, int _VIT, int _id);
    /// @brief 時の救助隊仕様: ボスコンストラクタ
    Enemy(ENEMY_TYPE _enemy_type, int _id, int _floor);
    ~Enemy();

    void walk(std::vector<class Tile> _tiles, class Character& _player, const std::vector<class Enemy>& _otherEnemies);
    void walkTo(Ivec2 _destination, std::vector<class Tile> _tiles, class Character& _player, const std::vector<class Enemy>& _otherEnemies);
=======
    Enemy(const Enemy& other);
    Enemy& operator=(const Enemy& other);
    Enemy(ENEMY_TYPE _enemy_type, int _id);
    Enemy(int _x, int _y, int _maxHP, int _STR, int _VIT, int _id);
    ~Enemy();

    void walk(const std::vector<class Tile>& _tiles, class Character& _player, const std::vector<class Enemy>& _otherEnemies);
    void walkTo(Ivec2 _destination, const std::vector<class Tile>& _tiles, class Character& _player, const std::vector<class Enemy>& _otherEnemies);
>>>>>>> unchunks/Rogueをポケダンに
    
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
    ENEMY_TYPE getEnemyType() {return enemy_type;}
<<<<<<< HEAD
    bool isBoss() const {return mIsBoss;}

    int ID;
    int EXP;
=======

    int ID;
    int EXP = 0;
>>>>>>> unchunks/Rogueをポケダンに

private:
    std::deque<Ivec2> route;
    Ivec2 goal;
    Ivec2 nextPos;
    int elapsedTurn;
    ENEMY_TYPE enemy_type;
<<<<<<< HEAD
    bool mIsBoss;
};
=======
};
>>>>>>> unchunks/Rogueをポケダンに
