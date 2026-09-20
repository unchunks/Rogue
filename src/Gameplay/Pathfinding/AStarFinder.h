#pragma once

#include <deque>
#include <vector>
#include "../../Ivec2.h"
#include "../../GenerateDungeon/Enum.h"
#include "../../GenerateDungeon/Const.h"

class AStarFinder
{
public:
    AStarFinder();

    std::deque<Ivec2> FindPath(
        const CELL_TYPE dungeon[FLOOR_H][FLOOR_W],
        Ivec2 start,
        Ivec2 goal
    );

    static DIRECTION Opposite(DIRECTION dir)
    {
        switch (dir)
        {
        case LEFT:  return RIGHT;
        case RIGHT: return LEFT;
        case UP:    return DOWN;
        case DOWN:  return UP;
        default:    return NO_DIRECTION;
        }
    }

private:
    struct Node
    {
        Ivec2 pos;
        int cost = 0;
        int heuristic = 0;
        int totalCost() const { return cost + heuristic; }
        DIRECTION parentDir = NO_DIRECTION;
        SEARCH_STATUS status = SEARCH_NO_CHECK;
        bool isWalkable = false;
    };

    static int ManhattanDistance(Ivec2 a, Ivec2 b)
    {
        return std::abs(a.x - b.x) + std::abs(a.y - b.y);
    }
};
