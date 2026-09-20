#include "GenerateDungeon/AStar.h"
#include "Gameplay/Pathfinding/AStarFinder.h"

namespace AStar
{
    Ivec2 CheckMatrix[4] = {
        Ivec2(-1, 0),  // 左
        Ivec2(1, 0),   // 右
        Ivec2(0, -1),  // 上
        Ivec2(0, 1)    // 下
    };

    MAPCELL astar_map_data[FLOOR_H][FLOOR_W];
    Ivec2 start, goal;
    std::deque<Ivec2> astar_route;
}

int AStar::GetDistance(int from_x, int from_y)
{
    return abs(from_x - goal.x) + abs(from_y - goal.y);
}

int AStar::BackTrace(int x, int y)
{
    if (x == start.x && y == start.y) return 0;
    int parent_way = static_cast<int>(astar_map_data[y][x].parent);
    return BackTrace(x + CheckMatrix[parent_way].x, y + CheckMatrix[parent_way].y) + 1;
}

int AStar::Search()
{
    return 0;
}

void AStar::TraceRoute(int x, int y)
{
    (void)x; (void)y;
}

std::deque<Ivec2> AStar::AStar(CELL_TYPE def_data[FLOOR_H][FLOOR_W], Ivec2 _start, Ivec2 _goal)
{
    AStarFinder finder;
    astar_route = finder.FindPath(def_data, _start, _goal);
    start = _start;
    goal = _goal;
    return astar_route;
}
