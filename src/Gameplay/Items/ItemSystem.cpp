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

    if (AbilitySystem::TryEmberHeartSurvive(_target, _damage, _eventBus))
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

std::vector<Enemy*> findEnemiesInEarshot(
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
            if (std::max(dx, dy) <= TOOL_CORRIDOR_RANGE)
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
        return ITEM_FIREFLY_BERRY;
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
        publishLog(_ctx.eventBus, "その道具は 持っていない！");
        return result;
    }

    if (_type == ITEM_LIFE_EMBER)
    {
        publishLog(_ctx.eventBus, "命の火種は 倒れたときに ひとりでに燃え上がる！");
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
    case ITEM_FIREFLY_BERRY:
    case ITEM_AMBER_PLUM:
    {
        const int healAmount = Item::getHealAmountForType(_type, _ctx.player.getMaxHP());
        const int prevHp = _ctx.player.getNowHP();
        _ctx.player.healed(healAmount);
        const int actualHeal = _ctx.player.getNowHP() - prevHp;

        const std::string itemName = Item::getNameForType(_type);
        const bool isBerry = (_type == ITEM_FIREFLY_BERRY || _type == ITEM_AMBER_PLUM);
        const std::string verb = isBerry ? "食べた！" : "飲んだ！";

        if (actualHeal > 0)
        {
            if (_type == ITEM_HEAL_LARGE)
            {
                publishLog(_ctx.eventBus, itemName + "を " + verb + " HPが すべて回復した！");
            }
            else
            {
                publishLog(_ctx.eventBus, itemName + "を " + verb + " HPが " + std::to_string(actualHeal) + " 回復した！");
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
            publishLog(_ctx.eventBus, itemName + "を " + verb + " しかし 傷は どこにもなかった！");
        }
        break;
    }

    case ITEM_LAMP_OIL:
    case ITEM_FINE_LAMP_OIL:
    {
        const int amount = (_type == ITEM_LAMP_OIL) ? LAMP_OIL_RESTORE : _ctx.player.getMaxOil();
        publishLog(_ctx.eventBus, Item::getNameForType(_type) + "を ランタンに ついだ！");
        const int restored = _ctx.restoreOil ? _ctx.restoreOil(amount) : _ctx.player.restoreOil(amount);
        if (restored <= 0)
        {
            publishLog(_ctx.eventBus, "しかし 油は もう いっぱいだった！");
        }
        break;
    }

    case ITEM_FIRECRACKER:
    {
        const Ivec2 frontPos = _ctx.player.getFrontDataPos();
        Enemy* target = findAliveEnemyAt(frontPos, _ctx.enemies);
        if (target != nullptr)
        {
            const int dealt = applyFixedDamageToEnemy(_ctx.player, *target, FIRECRACKER_DAMAGE, _ctx.eventBus);
            publishLog(_ctx.eventBus, "かんしゃく玉が はじけた！ " + target->getName() + "に " + std::to_string(dealt) + "の ダメージ！");
            if (target->getState() == DEAD)
            {
                publishLog(_ctx.eventBus, target->getName() + "を 倒した！");
            }
        }
        else
        {
            publishLog(_ctx.eventBus, "かんしゃく玉が はじけた！ しかし 目の前には だれもいなかった！");
        }
        break;
    }

    case ITEM_SWIFT_CANDY:
    {
        _ctx.player.applySpeedBoost(SWIFT_CANDY_TURNS);
        publishLog(_ctx.eventBus, "はやて飴を なめた！ " + std::to_string(SWIFT_CANDY_TURNS) + "ターンのあいだ 2回行動できる！");
        break;
    }

    case ITEM_LEAP_MIRROR:
    {
        if (_ctx.getRandomPos)
        {
            const Ivec2 dest = _ctx.getRandomPos();
            _ctx.player.setDataPos(dest);
            _ctx.player.isMoved = false;
            result.checkFloorPickups = true;
        }
        publishLog(_ctx.eventBus, "跳び鏡を のぞきこんだ！ 気がつくと 別の場所にいた！");
        break;
    }

    case ITEM_LULLABY_BOX:
    {
        std::vector<Enemy*> targets = findEnemiesInEarshot(_ctx.player, _ctx.enemies, _ctx.rooms);
        for (Enemy* enemy : targets)
        {
            enemy->applySleep(LULLABY_BOX_TURNS);
        }
        if (!targets.empty())
        {
            publishLog(_ctx.eventBus, "子守りオルゴールを 鳴らした！ まわりの敵が ねむりに落ちた！");
        }
        else
        {
            publishLog(_ctx.eventBus, "子守りオルゴールを 鳴らした！ しかし 聞くものは いなかった！");
        }
        break;
    }

    case ITEM_HOMING_THREAD:
    {
        if (_ctx.currentFloor < _ctx.totalFloors)
        {
            result.advanceFloor = true;
            publishLog(_ctx.eventBus, "帰り糸を たぐった！ 次の階へ 引きよせられた！");
        }
        else
        {
            result.escapeDungeon = true;
            publishLog(_ctx.eventBus, "帰り糸を たぐった！ 灯守の宿へ 帰りついた！");
        }
        break;
    }

    case ITEM_HUSH_BELL:
    {
        std::vector<Enemy*> targets = findEnemiesInEarshot(_ctx.player, _ctx.enemies, _ctx.rooms);
        for (Enemy* enemy : targets)
        {
            enemy->applyPetrify(HUSH_BELL_TURNS);
        }
        if (!targets.empty())
        {
            publishLog(_ctx.eventBus, "しずめ鈴を 鳴らした！ 敵の動きが 止まった！");
        }
        else
        {
            publishLog(_ctx.eventBus, "しずめ鈴を 鳴らした！ しかし 聞くものは いなかった！");
        }
        break;
    }

    case ITEM_FEATHER_DART:
    {
        publishLog(_ctx.eventBus, "羽矢を 投げた！");
        DIRECTION dir = _ctx.player.getDir();
        if (dir == NO_DIRECTION)
        {
            dir = DOWN;
        }
        const Ivec2 step = SkillSystem::DirectionOffset(dir);
        bool hit = false;
        if (_ctx.floor != nullptr && (step.x != 0 || step.y != 0))
        {
            for (int dist = 1; dist <= FEATHER_DART_RANGE; ++dist)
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
                    const int dealt = applyFixedDamageToEnemy(_ctx.player, *target, FEATHER_DART_DAMAGE, _ctx.eventBus);
                    publishLog(_ctx.eventBus, target->getName() + "に " + std::to_string(dealt) + "の ダメージ！");
                    if (target->getState() == DEAD)
                    {
                        publishLog(_ctx.eventBus, target->getName() + "を 倒した！");
                    }
                    break;
                }
            }
        }
        if (!hit)
        {
            publishLog(_ctx.eventBus, "しかし だれにも 当たらなかった！");
        }
        break;
    }

    case ITEM_ICE_BALL:
    {
        publishLog(_ctx.eventBus, "氷玉が 砕けちった！");
        bool hit = false;
        for (Enemy& enemy : _ctx.enemies)
        {
            if (enemy.getState() == DEAD)
            {
                continue;
            }
            const Ivec2 diff = enemy.getDataPos() - playerPos;
            if (std::max(std::abs(diff.x), std::abs(diff.y)) > ICE_BALL_RANGE)
            {
                continue;
            }
            hit = true;
            const int dealt = applyFixedDamageToEnemy(_ctx.player, enemy, ICE_BALL_DAMAGE, _ctx.eventBus);
            publishLog(_ctx.eventBus, enemy.getName() + "に " + std::to_string(dealt) + "の ダメージ！");
            if (enemy.getState() == DEAD)
            {
                publishLog(_ctx.eventBus, enemy.getName() + "を 倒した！");
            }
        }
        if (!hit)
        {
            publishLog(_ctx.eventBus, "しかし だれにも 当たらなかった！");
        }
        break;
    }

    case ITEM_STAR_CHART:
    {
        if (_ctx.revealMap)
        {
            _ctx.revealMap();
        }
        publishLog(_ctx.eventBus, "星図を 広げた！ この階の すみずみまで 見わたせる！");
        break;
    }

    case ITEM_POWER_TEA:
    {
        _ctx.player.boostStats(TEA_STATUS_BONUS, 0);
        publishLog(_ctx.eventBus, "ちから茶を 飲んだ！ STRが " + std::to_string(TEA_STATUS_BONUS) + " 上がった！");
        break;
    }

    case ITEM_GUARD_TEA:
    {
        _ctx.player.boostStats(0, TEA_STATUS_BONUS);
        publishLog(_ctx.eventBus, "まもり茶を 飲んだ！ VITが " + std::to_string(TEA_STATUS_BONUS) + " 上がった！");
        break;
    }

    case ITEM_CLEAR_WATER:
    {
        _ctx.player.clearStatusConditions();
        const int prevHp = _ctx.player.getNowHP();
        _ctx.player.healed(CLEAR_WATER_HEAL);
        const int actualHeal = _ctx.player.getNowHP() - prevHp;
        publishLog(_ctx.eventBus, "澄み水を 飲んだ！ 体の よどみが 消えていく！");
        if (_ctx.eventBus && actualHeal > 0)
        {
            _ctx.eventBus->Publish(HealEvent{
                _ctx.player.getName(), actualHeal, _ctx.player.getNowHP(), _ctx.player.getMaxHP(), playerPos.x, playerPos.y
            });
        }
        break;
    }

    case ITEM_WIND_SPRING:
    {
        for (int slot = 0; slot < SKILL_SLOT_COUNT; ++slot)
        {
            _ctx.player.setSkillCooldown(slot, 0);
        }
        publishLog(_ctx.eventBus, "早巻きぜんまいを 巻いた！ すべての灯技が すぐに使える！");
        break;
    }

    case ITEM_PARTY_STEW:
    {
        const int prevHp = _ctx.player.getNowHP();
        _ctx.player.healed(PARTY_STEW_HEAL);
        const int actualHeal = _ctx.player.getNowHP() - prevHp;
        publishLog(_ctx.eventBus, "みんなの鍋を 囲んだ！ 体の芯から あたたまる！");
        if (_ctx.eventBus && actualHeal > 0)
        {
            _ctx.eventBus->Publish(HealEvent{
                _ctx.player.getName(), actualHeal, _ctx.player.getNowHP(), _ctx.player.getMaxHP(), playerPos.x, playerPos.y
            });
        }
        if (_ctx.healPartners)
        {
            _ctx.healPartners(PARTY_STEW_HEAL);
        }
        break;
    }

    case ITEM_CALLING_WHISTLE:
    {
        Ivec2 dest;
        if (_ctx.findLostOne && _ctx.findLostOne(dest))
        {
            _ctx.player.setDataPos(dest);
            _ctx.player.isMoved = false;
            result.checkFloorPickups = true;
            publishLog(_ctx.eventBus, "呼び子の笛を 吹いた！ 迷い子の声が すぐそばに聞こえる！");
        }
        else
        {
            publishLog(_ctx.eventBus, "呼び子の笛を 吹いた！ しかし 返事は なかった…");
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
        publishLog(_eventBus, "足もとに もう道具があって 置けない！");
        return false;
    }
    if (!_inventory.remove(_type, 1))
    {
        return false;
    }
    _floorItems.emplace_back(_type, _pos, 1);
    publishLog(_eventBus, Item::getNameForType(_type) + "を 足もとに置いた！");
    return true;
}

bool ItemSystem::TryConsumeLifeEmber(
    Player& _player,
    ItemInventory& _inventory,
    EventBus* _eventBus)
{
    if (_player.getState() != DEAD && _player.getNowHP() > 0)
    {
        return false;
    }
    if (_inventory.getCount(ITEM_LIFE_EMBER) <= 0)
    {
        return false;
    }
    if (!_inventory.remove(ITEM_LIFE_EMBER, 1))
    {
        return false;
    }

    _player.setState(ALIVE);
    const int reviveHp = std::max(1, (_player.getMaxHP() * LIFE_EMBER_HP_PERCENT) / 100);
    _player.setNowHP(reviveHp);
    _player.isMoved = false;

    const Ivec2 pos = _player.getDataPos();
    publishLog(_eventBus, "命の火種が 燃え上がった！ " + _player.getName() + "は 起き上がった！");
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
    EventBus* _eventBus,
    double _coinMultiplier)
{
    for (auto it = _floorItems.begin(); it != _floorItems.end(); ++it)
    {
        if (it->getPos() != _pos)
        {
            continue;
        }

        const ITEM_TYPE type = it->getType();
        int amount = it->getAmount();

        if (Item::isCurrency(type))
        {
            amount = std::max(1, static_cast<int>(amount * _coinMultiplier));
            _collectedCoins += amount;
            const std::string label = std::to_string(amount) + "ルク";
            publishLog(_eventBus, label + "を 拾った！");
            if (_eventBus)
            {
                _eventBus->Publish(ItemPickupEvent{label, type, _pos.x, _pos.y});
            }
            _floorItems.erase(it);
            return true;
        }

        if (!_inventory.add(type, amount))
        {
            publishLog(_eventBus, "バッグが いっぱいで " + it->getName() + "を 拾えなかった！");
            return false;
        }

        if (Item::isStackable(type) && amount > 1)
        {
            publishLog(_eventBus, it->getName() + "を " + std::to_string(amount) + "本 拾った！");
        }
        else
        {
            publishLog(_eventBus, it->getName() + "を 拾った！");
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
            {ITEM_FIREFLY_BERRY, 15},
            {ITEM_LAMP_OIL, 13},
            {ITEM_LUK_COIN, 12},
            {ITEM_HEAL_SMALL, 10},
            {ITEM_FEATHER_DART, 9},
            {ITEM_CLEAR_WATER, 5},
            {ITEM_LEAP_MIRROR, 5},
            {ITEM_LULLABY_BOX, 5},
            {ITEM_FIRECRACKER, 5},
            {ITEM_AMBER_PLUM, 4},
            {ITEM_HEAL_MEDIUM, 3},
            {ITEM_STAR_CHART, 4},
            {ITEM_SWIFT_CANDY, 2},
            {ITEM_HUSH_BELL, 2},
            {ITEM_ICE_BALL, 2},
            {ITEM_CALLING_WHISTLE, 2},
            {ITEM_LIFE_EMBER, 2}
        };
        return pickWeighted(shallowTable, _roll100);
    }
    if (_floorNum <= 4)
    {
        static const std::vector<WeightedItemEntry> midTable = {
            {ITEM_LAMP_OIL, 10},
            {ITEM_LUK_COIN, 10},
            {ITEM_FIREFLY_BERRY, 8},
            {ITEM_HEAL_MEDIUM, 8},
            {ITEM_AMBER_PLUM, 7},
            {ITEM_FEATHER_DART, 8},
            {ITEM_FINE_LAMP_OIL, 5},
            {ITEM_FIRECRACKER, 5},
            {ITEM_ICE_BALL, 4},
            {ITEM_SWIFT_CANDY, 5},
            {ITEM_LEAP_MIRROR, 3},
            {ITEM_LULLABY_BOX, 4},
            {ITEM_HUSH_BELL, 4},
            {ITEM_CLEAR_WATER, 4},
            {ITEM_STAR_CHART, 3},
            {ITEM_HOMING_THREAD, 2},
            {ITEM_LIFE_EMBER, 3},
            {ITEM_PARTY_STEW, 3},
            {ITEM_WIND_SPRING, 2},
            {ITEM_CALLING_WHISTLE, 2}
        };
        return pickWeighted(midTable, _roll100);
    }
    static const std::vector<WeightedItemEntry> deepTable = {
        {ITEM_LUK_COIN, 10},
        {ITEM_AMBER_PLUM, 9},
        {ITEM_HEAL_LARGE, 8},
        {ITEM_FINE_LAMP_OIL, 9},
        {ITEM_LAMP_OIL, 6},
        {ITEM_FEATHER_DART, 8},
        {ITEM_FIREFLY_BERRY, 3},
        {ITEM_LIFE_EMBER, 6},
        {ITEM_SWIFT_CANDY, 5},
        {ITEM_FIRECRACKER, 4},
        {ITEM_ICE_BALL, 5},
        {ITEM_LULLABY_BOX, 4},
        {ITEM_HUSH_BELL, 4},
        {ITEM_HOMING_THREAD, 3},
        {ITEM_PARTY_STEW, 5},
        {ITEM_WIND_SPRING, 3},
        {ITEM_POWER_TEA, 2},
        {ITEM_GUARD_TEA, 2},
        {ITEM_CLEAR_WATER, 2},
        {ITEM_STAR_CHART, 1},
        {ITEM_CALLING_WHISTLE, 1}
    };
    return pickWeighted(deepTable, _roll100);
}

int ItemSystem::RollItemAmount(ITEM_TYPE _type)
{
    if (_type == ITEM_FEATHER_DART)
    {
        const int span = FEATHER_DART_SPAWN_MAX - FEATHER_DART_SPAWN_MIN + 1;
        return FEATHER_DART_SPAWN_MIN + (random_num(random_engine) % span);
    }
    if (_type == ITEM_LUK_COIN)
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

    // フロアごとに最低1つはルクまたは油系を配置し探索の楽しさを保つ
    const ITEM_TYPE bonusType = (_floorNum % 2 == 1) ? ITEM_LUK_COIN : ITEM_LAMP_OIL;
    items.emplace_back(bonusType, _getRandomPos(), RollItemAmount(bonusType));
    return items;
}

bool ItemSystem::TryDropEnemyItem(
    int _floorNum,
    Ivec2 _pos,
    std::vector<Item>& _floorItems,
    const std::string& _enemyName,
    EventBus* _eventBus,
    int _bonusPercent)
{
    if (_pos.x < 0 || _pos.y < 0 || hasItemAt(_pos, _floorItems))
    {
        return false;
    }

    const int chanceRoll = random_num(random_engine) % 100;
    if (chanceRoll >= ENEMY_DROP_CHANCE_PERCENT + _bonusPercent)
    {
        return false;
    }

    const int itemRoll = random_num(random_engine) % 100;
    const ITEM_TYPE type = RollFloorItemType(_floorNum, itemRoll);
    const int amount = RollItemAmount(type);
    _floorItems.emplace_back(type, _pos, amount);
    publishLog(_eventBus, _enemyName + "は " + Item::getNameForType(type) + "を 落とした！");
    return true;
}
