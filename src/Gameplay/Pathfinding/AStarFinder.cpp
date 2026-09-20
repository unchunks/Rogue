#include "AStarFinder.h"
#include <queue>
#include <cmath>

AStarFinder::AStarFinder()
{
}

std::deque<Ivec2> AStarFinder::FindPath(
    const CELL_TYPE dungeon[FLOOR_H][FLOOR_W],
    Ivec2 start,
    Ivec2 goal)
{
    std::deque<Ivec2> route;

    if (start.x < 0 || start.x >= FLOOR_W || start.y < 0 || start.y >= FLOOR_H ||
        goal.x < 0 || goal.x >= FLOOR_W || goal.y < 0 || goal.y >= FLOOR_H)
    {
        return route;
    }

    if (start == goal)
    {
        route.push_back(start);
        return route;
    }

    // グリッドノードの初期化
    Node grid[FLOOR_H][FLOOR_W];
    for (int y = 0; y < FLOOR_H; y++)
    {
        for (int x = 0; x < FLOOR_W; x++)
        {
            grid[y][x].pos = Ivec2(x, y);
            grid[y][x].cost = 999999;
            grid[y][x].heuristic = ManhattanDistance(Ivec2(x, y), goal);
            grid[y][x].parentDir = NO_DIRECTION;
            grid[y][x].status = SEARCH_NO_CHECK;
            CELL_TYPE cell = dungeon[y][x];
            grid[y][x].isWalkable = (cell == FLOOR || cell == AISLE || cell == STEP);
        }
    }

    if (!grid[goal.y][goal.x].isWalkable)
    {
        return route;
    }

    struct QueueItem
    {
        int totalCost;
        Ivec2 pos;

        bool operator>(const QueueItem& other) const
        {
            return totalCost > other.totalCost;
        }
    };

    std::priority_queue<QueueItem, std::vector<QueueItem>, std::greater<QueueItem>> openQueue;

    grid[start.y][start.x].cost = 0;
    grid[start.y][start.x].status = SEARCH_OPEN;
    openQueue.push({grid[start.y][start.x].totalCost(), start});

    const Ivec2 dirOffsets[4] = {
        Ivec2(-1, 0), // LEFT
        Ivec2(1, 0),  // RIGHT
        Ivec2(0, -1), // UP
        Ivec2(0, 1)   // DOWN
    };
    const DIRECTION dirs[4] = { LEFT, RIGHT, UP, DOWN };

    bool found = false;

    while (!openQueue.empty())
    {
        QueueItem currentItem = openQueue.top();
        openQueue.pop();

        Ivec2 cur = currentItem.pos;
        Node& curNode = grid[cur.y][cur.x];

        if (curNode.status == SEARCH_CLOSE)
        {
            continue;
        }
        curNode.status = SEARCH_CLOSE;

        if (cur == goal)
        {
            found = true;
            break;
        }

        for (int i = 0; i < 4; i++)
        {
            Ivec2 next = cur + dirOffsets[i];

            if (next.x < 0 || next.x >= FLOOR_W || next.y < 0 || next.y >= FLOOR_H)
            {
                continue;
            }

            Node& nextNode = grid[next.y][next.x];
            if (!nextNode.isWalkable || nextNode.status == SEARCH_CLOSE)
            {
                continue;
            }

            int newCost = curNode.cost + 1;
            if (nextNode.status == SEARCH_NO_CHECK || newCost < nextNode.cost)
            {
                nextNode.cost = newCost;
                // 親の方向（curからnextへ進んだので、nextから親を指す方向は逆向き）
                nextNode.parentDir = Opposite(dirs[i]);
                nextNode.status = SEARCH_OPEN;
                openQueue.push({nextNode.totalCost(), next});
            }
        }
    }

    if (found)
    {
        Ivec2 cur = goal;
        while (true)
        {
            route.push_front(cur);
            if (cur == start)
            {
                break;
            }

            DIRECTION parentDir = grid[cur.y][cur.x].parentDir;
            if (parentDir == NO_DIRECTION)
            {
                break;
            }

            switch (parentDir)
            {
            case LEFT:  cur.x -= 1; break;
            case RIGHT: cur.x += 1; break;
            case UP:    cur.y -= 1; break;
            case DOWN:  cur.y += 1; break;
            default: break;
            }
        }
    }

    return route;
}
