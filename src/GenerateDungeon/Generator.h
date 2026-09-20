#pragma once

#include <iomanip>
#include <vector>
#include <string>
#include <fstream>
#include <random>

#include "../../Ivec2.h"

#include "Area.h"
#include "Room.h"
#include "Player.h"
#include "Enemy.h"
#include "Enum.h"
#include "Const.h"

class Generator
{
public:
    Generator();
    ~Generator();

    Area getArea(int id) const { return areas[id]; }
    Room getRoom(int id) const { return rooms[id]; }
    int getAreaNum() const { return static_cast<int>(areas.size()); }
    int getRoomNum() const { return static_cast<int>(rooms.size()); }

    /// @brief ランダムなデータ系座標を返す
    Ivec2 getRandomFloorDataPos();

    int areaCount = 0;
    int randomNumber;

    CELL_TYPE buff[BUFF_FLOOR_H][BUFF_FLOOR_W];

protected:
    // GoF Template Method を意識した共通初期化処理。
    // 各生成アルゴリズムは generate() の先頭でこれを呼び、
    // 「床・エリア・部屋の初期状態を整える」手順を共有する。
    void resetGenerationState();

    void initFloor();
    void fillSurround();
    void eraseDeadEnd();
    void randomEraseDeadEnd();
    void identificationWallKind();
    void outputMap();

    void outputMap_forDebug();
    
    CELL_TYPE floorTYPE[FLOOR_H][FLOOR_W];
    std::vector<Area> areas = std::vector<Area>(1, Area(0, 0, FLOOR_W, FLOOR_H));
    std::vector<Room> rooms = std::vector<Room>(1, Room(ROOM_MARGIN, ROOM_MARGIN, FLOOR_W - 2*ROOM_MARGIN, FLOOR_H - 2*ROOM_MARGIN));
};
