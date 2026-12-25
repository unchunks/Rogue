#include "GenerateDungeon/Hall.h"

#include <algorithm>
#include <cstdlib>

extern std::mt19937 random_engine;
extern std::uniform_int_distribution<int> random_num;

namespace
{
/// @brief _min 以上 _max 以下の整数
int between(int _min, int _max)
{
    return _min + random_num(random_engine) % (_max - _min + 1);
}

void carveRoom(CELL_TYPE _floor[FLOOR_H][FLOOR_W], const Room& _room)
{
    for (int y = _room.y; y < _room.y + _room.h; ++y)
    {
        for (int x = _room.x; x < _room.x + _room.w; ++x)
        {
            _floor[y][x] = FLOOR;
        }
    }
}

/// @brief 部屋の中心どうしを、直角に曲がる通路でつなぐ
void carveAisle(CELL_TYPE _floor[FLOOR_H][FLOOR_W], const Room& _from, const Room& _to)
{
    int x = _from.x + _from.w / 2, y = _from.y + _from.h / 2;
    const int goalX = _to.x + _to.w / 2, goalY = _to.y + _to.h / 2;
    const auto dig = [&]() {
        if (_floor[y][x] == WALL_ALL)
        {
            _floor[y][x] = AISLE;
        }
    };
    while (x != goalX) { dig(); x += goalX > x ? 1 : -1; }
    while (y != goalY) { dig(); y += goalY > y ? 1 : -1; }
    dig();
}
} // namespace

void GreatHall::generate()
{
    resetGenerationState();
    rooms.clear();

    const int w = between(17, 21), h = between(13, 16);
    const Room hall((FLOOR_W - w) / 2 + between(-1, 1), (FLOOR_H - h) / 2 + between(-2, 2), w, h);
    rooms.push_back(hall);
    carveRoom(floorTYPE, hall);

    // まわりの小部屋。広間の四方から3つか4つ
    const Room corners[4] = {
        Room(hall.x + between(1, w - 7), 3, between(5, 7), between(4, 5)),
        Room(hall.x + between(1, w - 7), FLOOR_H - 8, between(5, 7), between(4, 5)),
        Room(2, hall.y + between(1, h - 6), between(4, 5), between(4, 6)),
        Room(FLOOR_W - 7, hall.y + between(1, h - 6), between(4, 5), between(4, 6)),
    };
    const int skip = between(0, 5);
    for (int i = 0; i < 4; ++i)
    {
        if (i == skip)
        {
            continue;
        }
        rooms.push_back(corners[i]);
        carveRoom(floorTYPE, corners[i]);
        carveAisle(floorTYPE, corners[i], hall);
    }

    // 柱は離して立てるので、道をふさがない
    for (int y = hall.y + 2; y < hall.y + hall.h - 2; y += 3)
    {
        for (int x = hall.x + 2; x < hall.x + hall.w - 2; x += 3)
        {
            const bool middle = std::abs(x - (hall.x + hall.w / 2)) <= 2 && std::abs(y - (hall.y + hall.h / 2)) <= 2;
            if (!middle && random_num(random_engine) % 100 < 72)
            {
                floorTYPE[y][x] = WALL_ALL;
            }
        }
    }

    outputMap_forDebug();
    fillSurround();
    identificationWallKind();

    // 階段は小部屋のどれかに置き、広間を横切らせる
    const Room& last = rooms[static_cast<size_t>(between(1, static_cast<int>(rooms.size()) - 1))];
    floorTYPE[last.y + between(1, last.h - 2)][last.x + between(1, last.w - 2)] = STEP;
    outputMap();
}

void RestHollow::generate()
{
    resetGenerationState();
    rooms.clear();

    const int w = between(9, 11), h = between(7, 8);
    const Room hollow((FLOOR_W - w) / 2 + between(-4, 4), (FLOOR_H - h) / 2 + between(-3, 3), w, h);
    const bool rightSide = random_num(random_engine) % 2 == 0;
    const Room porch(rightSide ? hollow.x + w + 4 : hollow.x - 9, hollow.y + between(0, 3), 5, 5);
    rooms.push_back(hollow);
    rooms.push_back(porch);
    carveRoom(floorTYPE, hollow);
    carveRoom(floorTYPE, porch);
    carveAisle(floorTYPE, porch, hollow);

    outputMap_forDebug();
    fillSurround();
    identificationWallKind();

    floorTYPE[porch.y + 2][porch.x + 2] = STEP;
    outputMap();
}
