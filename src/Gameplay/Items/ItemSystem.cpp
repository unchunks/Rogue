#include "Gameplay/Items/ItemSystem.h"

#include <algorithm>
#include <cstdlib>
#include <random>

#include "Core/GameEvents.h"
#include "Gameplay/Skills/AbilitySystem.h"
#include "Gameplay/Skills/SkillSystem.h"

extern std::mt19937 random_engine;
extern std::uniform_int_distribution<int> random_num;

namespace
{
void publishLog(EventBus* _bus, const std::string& _msg)
{
    if (_bus)
    {
        _bus->Publish(LogMessageEvent{_msg});
    }
}

Enemy* findAliveEnemyAt(Ivec2 _pos, std::vector<Enemy>& _enemies)
{
    for (auto& enemy : _enemies)
    {
        if (enemy.getState() != DEAD && enemy.getDataPos() == _pos)
        {
            return &enemy;
        }
    }
    return nullptr;
}

bool hasItemAt(Ivec2 _pos, const std::vector<Item>& _items)
{
    for (const auto& item : _items)
    {
        if (item.getPos() == _pos)
        {
            return true;
        }
    }
    return false;
}

int applyFixedDamageToEnemy(
    Character& _attacker,
    Enemy& _target,
    int _damage,
    EventBus* _eventBus)
{
    const int prevHp = _target.getNowHP();
    int dealt = 0;

    if (AbilitySystem::TrySturdySurvive(_target, _damage, _eventBus))
    {
        dealt = std::max(0, prevHp - 1);
    }
    else
    {
        dealt = _target.applyDirectDamage(_damage, true);
    }

    if (_eventBus)
    {
        const Ivec2 pos = _target.getDataPos();
        _eventBus->Publish(CombatEvent{
            _attacker.getName(),
            _target.getName(),
            dealt,
            _target.getState() == DEAD,
            false,
            false,
            pos.x,
            pos.y
        });
    }
    return dealt;
}

std::vector<Enemy*> findEnemiesForOrb(
    const Player& _player,
    std::vector<Enemy>& _enemies,
    const std::vector<Room>& _rooms)
{
    std::vector<Enemy*> affected;
    const Ivec2 playerPos = _player.getDataPos();

    bool playerInRoom = false;
    for (const auto& room : _rooms)
    {
        if (playerPos.x >= room.x && playerPos.x < room.x + room.w &&
            playerPos.y >= room.y && playerPos.y < room.y + room.h)
        {
            playerInRoom = true;
            break;
        }
    }

    for (auto& enemy : _enemies)
    {
        if (enemy.getState() == DEAD)
        {
            continue;
        }
        const Ivec2 ePos = enemy.getDataPos();
        if (playerInRoom)
        {
            if (ItemSystem::IsInSameRoom(playerPos, ePos, _rooms))
            {
                affected.push_back(&enemy);
            }
        }
        else
        {
            const int dx = std::abs(ePos.x - playerPos.x);
            const int dy = std::abs(ePos.y - playerPos.y);
            if (std::max(dx, dy) <= ORB_CORRIDOR_RANGE)
            {
                affected.push_back(&enemy);
            }
        }
    }
    return affected;
}

struct WeightedItemEntry
{
    ITEM_TYPE type;
    int weight;
};

ITEM_TYPE pickWeighted(const std::vector<WeightedItemEntry>& _table, int _roll100)
{
    int total = 0;
    for (const auto& entry : _table)
    {
        total += entry.weight;
    }
    if (total <= 0)
    {
        return ITEM_ORAN_BERRY;
    }
    const int target = ((_roll100 % 100) + 100) % 100 * total / 100;
    int acc = 0;
    for (const auto& entry : _table)
    {
        acc += entry.weight;
        if (target < acc)
        {
            return entry.type;
        }
    }
    return _table.back().type;
}
} // namespace

bool ItemSystem::IsInSameRoom(Ivec2 _a, Ivec2 _b, const std::vector<Room>& _rooms)
{
    for (const auto& room : _rooms)
    {
        const bool aIn = (_a.x >= room.x && _a.x < room.x + room.w &&
                          _a.y >= room.y && _a.y < room.y + room.h);
        if (!aIn)
        {
            continue;
        }
        const bool bIn = (_b.x >= room.x && _b.x < room.x + room.w &&
                          _b.y >= room.y && _b.y < room.y + room.h);
        if (bIn)
        {
            return true;
        }
    }
    return false;
}

ItemUseResult ItemSystem::UseItem(ITEM_TYPE _type, ItemUseContext& _ctx)
{
    ItemUseResult result;

    if (Item::isCurrency(_type) || _ctx.inventory.getCount(_type) <= 0)
    {
        publishLog(_ctx.eventBus, "アイテムを もっていない！");
        return result;
    }

    if (_type == ITEM_REVIVER_SEED)
    {
        publishLog(_ctx.eventBus, "ふっかつのタネは もっているだけで たおれたときに じどうで つかわれる！");
        return result;
    }

    if (!_ctx.inventory.remove(_type, 1))
    {
        return result;
    }

    _ctx.player.isMoved = false;
    result.consumedTurn = true;
    const Ivec2 playerPos = _ctx.player.getDataPos();

    switch (_type)
    {
    case ITEM_HEAL_SMALL:
    case ITEM_HEAL_MEDIUM:
    case ITEM_HEAL_LARGE:
    case ITEM_ORAN_BERRY:
    case ITEM_SITRUS_BERRY:
    {
        const int healAmount = Item::getHealAmountForType(_type, _ctx.player.getMaxHP());
        const int prevHp = _ctx.player.getNowHP();
        _ctx.player.healed(healAmount);
        const int actualHeal = _ctx.player.getNowHP() - prevHp;

        const std::string itemName = Item::getNameForType(_type);
        const bool isBerry = (_type == ITEM_ORAN_BERRY || _type == ITEM_SITRUS_BERRY);
        const std::string verb = isBerry ? "たべた！" : "のんだ！";

        if (actualHeal > 0)
        {
            if (_type == ITEM_HEAL_LARGE)
            {
                publishLog(_ctx.eventBus, itemName + "を " + verb + " HPが ぜんかいふく した！");
            }
            else
            {
                publishLog(_ctx.eventBus, itemName + "を " + verb + " HPが " + std::to_string(actualHeal) + " かいふくした！");
            }
            if (_ctx.eventBus)
            {
                _ctx.eventBus->Publish(HealEvent{
                    _ctx.player.getName(),
                    actualHeal,
                    _ctx.player.getNowHP(),
                    _ctx.player.getMaxHP(),
                    playerPos.x,
                    playerPos.y
                });
            }
        }
        else
        {
            publishLog(_ctx.eventBus, itemName + "を " + verb + " しかし HPは まんたんだった！");
        }
        break;
    }

    case ITEM_APPLE:
    {
        const int restored = _ctx.restoreBelly
            ? _ctx.restoreBelly(APPLE_BELLY_RESTORE)
            : _ctx.player.restoreBelly(APPLE_BELLY_RESTORE);
        publishLog(_ctx.eventBus, "リンゴを たべた！ おなかが " + std::to_string(restored > 0 ? restored : APPLE_BELLY_RESTORE) + " かいふくした！");
        break;
    }

    case ITEM_BIG_APPLE:
    {
        if (_ctx.restoreBelly)
        {
            _ctx.restoreBelly(BIG_APPLE_BELLY_RESTORE);
        }
        else
        {
            _ctx.player.restoreBelly(BIG_APPLE_BELLY_RESTORE);
        }
        publishLog(_ctx.eventBus, "おおきなリンゴを たべた！ おなかが まんぷくに なった！");
        break;
    }

    case ITEM_BLAST_SEED:
    {
        const Ivec2 frontPos = _ctx.player.getFrontDataPos();
        Enemy* target = findAliveEnemyAt(frontPos, _ctx.enemies);
        if (target != nullptr)
        {
            const int dealt = applyFixedDamageToEnemy(_ctx.player, *target, BLAST_SEED_DAMAGE, _ctx.eventBus);
            publishLog(_ctx.eventBus, "ばくれつのタネを たべた！ " + target->getName() + "に " + std::to_string(dealt) + "の ダメージ！");
            if (target->getState() == DEAD)
            {
                publishLog(_ctx.eventBus, target->getName() + "を たおした！");
            }
        }
        else
        {
            publishLog(_ctx.eventBus, "ばくれつのタネを たべた！ しかし めのまえに てきが いなかった！");
        }
        break;
    }

    case ITEM_QUICK_SEED:
    {
        _ctx.player.applySpeedBoost(QUICK_SEED_TURNS);
        publishLog(_ctx.eventBus, "すばやさのタネを たべた！ " + std::to_string(QUICK_SEED_TURNS) + "ターンのあいだ 2かい こうどうできる！");
        break;
    }

    case ITEM_WARP_ORB:
    {
        if (_ctx.getRandomPos)
        {
            const Ivec2 dest = _ctx.getRandomPos();
            _ctx.player.setDataPos(dest);
            _ctx.player.isMoved = false;
            result.checkFloorPickups = true;
        }
        publishLog(_ctx.eventBus, "ワープだまを つかった！ べつの ばしょへ ワープした！");
        break;
    }

    case ITEM_SLUMBER_ORB:
    {
        std::vector<Enemy*> targets = findEnemiesForOrb(_ctx.player, _ctx.enemies, _ctx.rooms);
        for (Enemy* enemy : targets)
        {
            enemy->applySleep(SLUMBER_ORB_TURNS);
        }
        if (!targets.empty())
        {
            publishLog(_ctx.eventBus, "すいみんだまを つかった！ まわりの てきが ねむりにおちた！");
        }
        else
        {
            publishLog(_ctx.eventBus, "すいみんだまを つかった！ しかし まわりに てきが いなかった！");
        }
        break;
    }

    case ITEM_ESCAPE_ORB:
    {
        if (_ctx.currentFloor < _ctx.totalFloors)
        {
            result.advanceFloor = true;
            publishLog(_ctx.eventBus, "あなぬけのだまを つかった！ つぎの フロアへ とんだ！");
        }
        else
        {
            result.escapeDungeon = true;
            publishLog(_ctx.eventBus, "あなぬけのだまを つかった！ ぶじに だっしゅつした！");
        }
        break;
    }

    case ITEM_PETRIFY_ORB:
    {
        std::vector<Enemy*> targets = findEnemiesForOrb(_ctx.player, _ctx.enemies, _ctx.rooms);
        for (Enemy* enemy : targets)
        {
            enemy->applyPetrify(PETRIFY_ORB_TURNS);
        }
        if (!targets.empty())
        {
            publishLog(_ctx.eventBus, "かなしばりだまを つかった！ てきの うごきを とめた！");
        }
        else
        {
            publishLog(_ctx.eventBus, "かなしばりだまを つかった！ しかし まわりに てきが いなかった！");
        }
        break;
    }

    case ITEM_IRON_THORN:
    {
        publishLog(_ctx.eventBus, "てつのトゲを なげた！");
        DIRECTION dir = _ctx.player.getDir();
        if (dir == NO_DIRECTION)
        {
            dir = DOWN;
        }
        const Ivec2 step = SkillSystem::DirectionOffset(dir);
        bool hit = false;
        if (_ctx.floor != nullptr && (step.x != 0 || step.y != 0))
        {
            for (int dist = 1; dist <= IRON_THORN_RANGE; ++dist)
            {
                const Ivec2 probe = playerPos + Ivec2(step.x * dist, step.y * dist);
                if (!SkillSystem::IsWalkableTile(_ctx.floor, probe))
                {
                    break;
                }
                Enemy* target = findAliveEnemyAt(probe, _ctx.enemies);
                if (target != nullptr)
                {
                    hit = true;
                    const int dealt = applyFixedDamageToEnemy(_ctx.player, *target, IRON_THORN_DAMAGE, _ctx.eventBus);
                    publishLog(_ctx.eventBus, target->getName() + "に " + std::to_string(dealt) + "の ダメージ！");
                    if (target->getState() == DEAD)
                    {
                        publishLog(_ctx.eventBus, target->getName() + "を たおした！");
                    }
                    break;
                }
            }
        }
        if (!hit)
        {
            publishLog(_ctx.eventBus, "しかし だれにも あたらなかった！");
        }
        break;
    }

    default:
        break;
    }

    return result;
}

bool ItemSystem::DropItem(
    ITEM_TYPE _type,
    ItemInventory& _inventory,
    std::vector<Item>& _floorItems,
    Ivec2 _pos,
    EventBus* _eventBus)
{
    if (Item::isCurrency(_type) || _inventory.getCount(_type) <= 0)
    {
        return false;
    }
    if (hasItemAt(_pos, _floorItems))
    {
        publishLog(_eventBus, "あしもとに すでに アイテムが あるため おけない！");
        return false;
    }
    if (!_inventory.remove(_type, 1))
    {
        return false;
    }
    _floorItems.emplace_back(_type, _pos, 1);
    publishLog(_eventBus, Item::getNameForType(_type) + "を じめんに おいた！");
    return true;
}

bool ItemSystem::TryConsumeReviverSeed(
    Player& _player,
    ItemInventory& _inventory,
    EventBus* _eventBus)
{
    if (_player.getState() != DEAD && _player.getNowHP() > 0)
    {
        return false;
    }
    if (_inventory.getCount(ITEM_REVIVER_SEED) <= 0)
    {
        return false;
    }
    if (!_inventory.remove(ITEM_REVIVER_SEED, 1))
    {
        return false;
    }

    _player.setState(ALIVE);
    const int reviveHp = std::max(1, (_player.getMaxHP() * REVIVER_SEED_HP_PERCENT) / 100);
    _player.setNowHP(reviveHp);
    _player.isMoved = false;

    const Ivec2 pos = _player.getDataPos();
    publishLog(_eventBus, "ふっかつのタネが はたらいた！ " + _player.getName() + "は げんきを とりもどした！");
    if (_eventBus)
    {
        _eventBus->Publish(HealEvent{
            _player.getName(),
            reviveHp,
            _player.getNowHP(),
            _player.getMaxHP(),
            pos.x,
            pos.y
        });
    }
    return true;
}

bool ItemSystem::PickUpAt(
    Ivec2 _pos,
    std::vector<Item>& _floorItems,
    ItemInventory& _inventory,
    int& _collectedCoins,
    EventBus* _eventBus)
{
    for (auto it = _floorItems.begin(); it != _floorItems.end(); ++it)
    {
        if (it->getPos() != _pos)
        {
            continue;
        }

        const ITEM_TYPE type = it->getType();
        const int amount = it->getAmount();

        if (Item::isCurrency(type))
        {
            _collectedCoins += amount;
            const std::string label = std::to_string(amount) + "ポケ";
            publishLog(_eventBus, label + "を ひろった！");
            if (_eventBus)
            {
                _eventBus->Publish(ItemPickupEvent{label, type, _pos.x, _pos.y});
            }
            _floorItems.erase(it);
            return true;
        }

        if (!_inventory.add(type, amount))
        {
            publishLog(_eventBus, "バッグが いっぱいで " + it->getName() + "を ひろえなかった！");
            return false;
        }

        if (Item::isStackable(type) && amount > 1)
        {
            publishLog(_eventBus, it->getName() + "を " + std::to_string(amount) + "ほん ひろった！");
        }
        else
        {
            publishLog(_eventBus, it->getName() + "を ひろった！");
        }
        if (_eventBus)
        {
            _eventBus->Publish(ItemPickupEvent{it->getName(), type, _pos.x, _pos.y});
        }
        _floorItems.erase(it);
        return true;
    }
    return false;
}

ITEM_TYPE ItemSystem::RollFloorItemType(int _floorNum, int _roll100)
{
    if (_floorNum <= 2)
    {
        static const std::vector<WeightedItemEntry> shallowTable = {
            {ITEM_ORAN_BERRY,   18},
            {ITEM_APPLE,        15},
            {ITEM_HEAL_SMALL,   12},
            {ITEM_IRON_THORN,   10},
            {ITEM_POKE_COIN,    12},
            {ITEM_WARP_ORB,      6},
            {ITEM_SLUMBER_ORB,   6},
            {ITEM_BLAST_SEED,    6},
            {ITEM_SITRUS_BERRY,  4},
            {ITEM_HEAL_MEDIUM,   4},
            {ITEM_QUICK_SEED,    3},
            {ITEM_PETRIFY_ORB,   2},
            {ITEM_REVIVER_SEED,  2}
        };
        return pickWeighted(shallowTable, _roll100);
    }
    else if (_floorNum <= 4)
    {
        static const std::vector<WeightedItemEntry> midTable = {
            {ITEM_ORAN_BERRY,   11},
            {ITEM_SITRUS_BERRY,  9},
            {ITEM_APPLE,        10},
            {ITEM_BIG_APPLE,     6},
            {ITEM_HEAL_MEDIUM,  10},
            {ITEM_IRON_THORN,    9},
            {ITEM_POKE_COIN,    10},
            {ITEM_BLAST_SEED,    7},
            {ITEM_QUICK_SEED,    6},
            {ITEM_WARP_ORB,      5},
            {ITEM_SLUMBER_ORB,   6},
            {ITEM_PETRIFY_ORB,   5},
            {ITEM_ESCAPE_ORB,    3},
            {ITEM_REVIVER_SEED,  3}
        };
        return pickWeighted(midTable, _roll100);
    }
    else
    {
        static const std::vector<WeightedItemEntry> deepTable = {
            {ITEM_SITRUS_BERRY, 12},
            {ITEM_HEAL_LARGE,   10},
            {ITEM_BIG_APPLE,    10},
            {ITEM_APPLE,         6},
            {ITEM_ORAN_BERRY,    6},
            {ITEM_IRON_THORN,   10},
            {ITEM_POKE_COIN,    10},
            {ITEM_REVIVER_SEED,  7},
            {ITEM_QUICK_SEED,    7},
            {ITEM_BLAST_SEED,    6},
            {ITEM_SLUMBER_ORB,   5},
            {ITEM_PETRIFY_ORB,   5},
            {ITEM_ESCAPE_ORB,    4},
            {ITEM_WARP_ORB,      2}
        };
        return pickWeighted(deepTable, _roll100);
    }
}

int ItemSystem::RollItemAmount(ITEM_TYPE _type)
{
    if (_type == ITEM_IRON_THORN)
    {
        const int span = IRON_THORN_SPAWN_MAX - IRON_THORN_SPAWN_MIN + 1;
        return IRON_THORN_SPAWN_MIN + (random_num(random_engine) % span);
    }
    if (_type == ITEM_POKE_COIN)
    {
        const int span = FLOOR_COIN_MAX - FLOOR_COIN_MIN + 1;
        return FLOOR_COIN_MIN + (random_num(random_engine) % span);
    }
    return 1;
}

std::vector<Item> ItemSystem::GenerateFloorItems(
    int _floorNum,
    const std::function<Ivec2()>& _getRandomPos)
{
    std::vector<Item> items;
    if (!_getRandomPos)
    {
        return items;
    }

    const int numItems = 3 + (_floorNum % 3);
    for (int i = 0; i < numItems; ++i)
    {
        const int roll = random_num(random_engine) % 100;
        const ITEM_TYPE type = RollFloorItemType(_floorNum, roll);
        const int amount = RollItemAmount(type);
        items.emplace_back(type, _getRandomPos(), amount);
    }

    // フロアごとに最低1つはポケまたはリンゴ系を配置し探索の楽しさを保つ
    const ITEM_TYPE bonusType = (_floorNum % 2 == 1) ? ITEM_POKE_COIN : ITEM_APPLE;
    items.emplace_back(bonusType, _getRandomPos(), RollItemAmount(bonusType));
    return items;
}

bool ItemSystem::TryDropEnemyItem(
    int _floorNum,
    Ivec2 _pos,
    std::vector<Item>& _floorItems,
    const std::string& _enemyName,
    EventBus* _eventBus)
{
    if (_pos.x < 0 || _pos.y < 0 || hasItemAt(_pos, _floorItems))
    {
        return false;
    }

    const int chanceRoll = random_num(random_engine) % 100;
    if (chanceRoll >= ENEMY_DROP_CHANCE_PERCENT)
    {
        return false;
    }

    const int itemRoll = random_num(random_engine) % 100;
    const ITEM_TYPE type = RollFloorItemType(_floorNum, itemRoll);
    const int amount = RollItemAmount(type);
    _floorItems.emplace_back(type, _pos, amount);
    publishLog(_eventBus, _enemyName + "は " + Item::getNameForType(type) + "を おとした！");
    return true;
}
