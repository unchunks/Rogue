#include "Gameplay/Dungeon/TrapSystem.h"

#include <algorithm>
#include <cmath>
#include <random>

#include "Core/GameEvents.h"
#include "Functions/RectUtils.h"

extern std::mt19937 random_engine;
extern std::uniform_int_distribution<int> random_num;

namespace
{
bool isForbidden(Ivec2 _pos, const std::vector<Ivec2>& _forbidden)
{
    for (const auto& f : _forbidden)
    {
        if (f == _pos)
        {
            return true;
        }
    }
    return false;
}

void drawRectFilled(SDL_Renderer* _renderer, int _x, int _y, int _w, int _h, SDL_Color _color)
{
    SDL_SetRenderDrawColor(_renderer, _color.r, _color.g, _color.b, _color.a);
    SDL_Rect r{_x, _y, _w, _h};
    SDL_RenderFillRect(_renderer, &r);
}

void drawTrapIcon(SDL_Renderer* _renderer, const Trap& _trap, int _tileScreenX, int _tileScreenY)
{
    const int size = 56;
    const int ox = _tileScreenX + (TILE_W - size) / 2;
    const int oy = _tileScreenY + (TILE_H - size) / 2;

    SDL_Color frameColor{180, 180, 180, 255};
    switch (_trap.getType())
    {
    case TRAP_POISON:  frameColor = {190, 70, 235, 255}; break;
    case TRAP_SLEEP:   frameColor = {80, 175, 255, 255}; break;
    case TRAP_WARP:    frameColor = {245, 215, 65, 255}; break;
    case TRAP_BLAST:   frameColor = {255, 85, 45, 255};  break;
    case TRAP_OIL_LEAK:   frameColor = {225, 160, 60, 255}; break;
    case TRAP_SKILL_SEAL: frameColor = {110, 225, 200, 255}; break;
    case TRAP_WEB:        frameColor = {215, 215, 230, 255}; break;
    case TRAP_SHADOW: frameColor = _trap.isActive() ? SDL_Color{225, 40, 70, 255} : SDL_Color{110, 110, 120, 255}; break;
    default: break;
    }

    drawRectFilled(_renderer, ox, oy, size, size, {20, 20, 28, 255});
    drawRectFilled(_renderer, ox + 3, oy + 3, size - 6, size - 6, frameColor);
    drawRectFilled(_renderer, ox + 7, oy + 7, size - 14, size - 14, {22, 24, 34, 255});

    switch (_trap.getType())
    {
    case TRAP_POISON:
        // 毒のクロスと滴
        drawRectFilled(_renderer, ox + 24, oy + 14, 8, 28, frameColor);
        drawRectFilled(_renderer, ox + 14, oy + 24, 28, 8, frameColor);
        drawRectFilled(_renderer, ox + 16, oy + 16, 6, 6, {235, 160, 255, 255});
        break;
    case TRAP_SLEEP:
        // ZZZ モチーフ
        drawRectFilled(_renderer, ox + 16, oy + 16, 24, 5, frameColor);
        drawRectFilled(_renderer, ox + 28, oy + 22, 8, 5, frameColor);
        drawRectFilled(_renderer, ox + 22, oy + 28, 8, 5, frameColor);
        drawRectFilled(_renderer, ox + 16, oy + 34, 24, 5, frameColor);
        break;
    case TRAP_WARP:
        // 渦巻き風ワープ枠
        drawRectFilled(_renderer, ox + 15, oy + 15, 26, 26, frameColor);
        drawRectFilled(_renderer, ox + 20, oy + 20, 16, 16, {22, 24, 34, 255});
        drawRectFilled(_renderer, ox + 24, oy + 24, 8, 8, frameColor);
        break;
    case TRAP_BLAST:
        // 爆発 X と中心コア
        for (int i = 0; i < 4; ++i)
        {
            drawRectFilled(_renderer, ox + 14 + i * 7, oy + 14 + i * 7, 7, 7, frameColor);
            drawRectFilled(_renderer, ox + 35 - i * 7, oy + 14 + i * 7, 7, 7, frameColor);
        }
        drawRectFilled(_renderer, ox + 23, oy + 23, 10, 10, {255, 230, 90, 255});
        break;
    case TRAP_SHADOW:
        // 影の牙・警告マーク
        drawRectFilled(_renderer, ox + 16, oy + 16, 6, 18, frameColor);
        drawRectFilled(_renderer, ox + 25, oy + 14, 6, 20, frameColor);
        drawRectFilled(_renderer, ox + 34, oy + 16, 6, 18, frameColor);
        drawRectFilled(_renderer, ox + 18, oy + 38, 20, 4, frameColor);
        break;
    case TRAP_OIL_LEAK:
        // こぼれた油のしずく
        drawRectFilled(_renderer, ox + 25, oy + 14, 6, 8, frameColor);
        drawRectFilled(_renderer, ox + 21, oy + 22, 14, 10, frameColor);
        drawRectFilled(_renderer, ox + 15, oy + 34, 26, 6, frameColor);
        break;
    case TRAP_SKILL_SEAL:
        // 封をするかんぬき
        drawRectFilled(_renderer, ox + 14, oy + 25, 28, 6, frameColor);
        drawRectFilled(_renderer, ox + 18, oy + 15, 6, 26, frameColor);
        drawRectFilled(_renderer, ox + 32, oy + 15, 6, 26, frameColor);
        break;
    case TRAP_WEB:
        // 十字と輪の巣
        drawRectFilled(_renderer, ox + 27, oy + 13, 2, 30, frameColor);
        drawRectFilled(_renderer, ox + 13, oy + 27, 30, 2, frameColor);
        for (int r = 6; r <= 12; r += 6)
        {
            drawRectFilled(_renderer, ox + 28 - r, oy + 28 - r, r * 2, 2, frameColor);
            drawRectFilled(_renderer, ox + 28 - r, oy + 26 + r, r * 2, 2, frameColor);
            drawRectFilled(_renderer, ox + 28 - r, oy + 28 - r, 2, r * 2, frameColor);
            drawRectFilled(_renderer, ox + 26 + r, oy + 28 - r, 2, r * 2, frameColor);
        }
        break;
    default:
        break;
    }
}
} // namespace

void TrapSystem::Clear()
{
    mTraps.clear();
}

void TrapSystem::AddTrap(const Trap& _trap)
{
    mTraps.push_back(_trap);
}

bool TrapSystem::hasTrapAt(Ivec2 _pos) const
{
    for (const auto& t : mTraps)
    {
        if (t.getPos() == _pos)
        {
            return true;
        }
    }
    return false;
}

void TrapSystem::InitFloor(
    int _floorNum,
    const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
    const std::vector<Ivec2>& _forbiddenPositions,
    const RandomPosFunc& _getRandomPos,
    int _extra)
{
    mTraps.clear();
    if (!_getRandomPos)
    {
        return;
    }

    const int floorOffset = std::max(0, _floorNum - 1);
    const int targetCount = std::min(TRAP_MAX_PER_FLOOR, TRAP_BASE_PER_FLOOR + floorOffset * TRAP_INCREMENT_PER_FLOOR) + _extra;

    constexpr int MAX_ATTEMPTS = 250;
    int attempts = 0;
    while (static_cast<int>(mTraps.size()) < targetCount && attempts < MAX_ATTEMPTS)
    {
        ++attempts;
        Ivec2 pos = _getRandomPos();
        if (pos.x < 0 || pos.x >= FLOOR_W || pos.y < 0 || pos.y >= FLOOR_H)
        {
            continue;
        }
        // 階段・壁・通路には配置しない（部屋の床タイルのみ）
        if (_floor[pos.y][pos.x] != FLOOR)
        {
            continue;
        }
        if (isForbidden(pos, _forbiddenPositions) || hasTrapAt(pos))
        {
            continue;
        }

        TRAP_TYPE type = static_cast<TRAP_TYPE>(random_num(random_engine) % static_cast<int>(TRAP_TYPE_NUMBER));
        mTraps.emplace_back(type, pos);
    }
}

bool TrapSystem::OnPlayerSteppedOn(
    Ivec2 _pos,
    Player& _player,
    std::vector<Enemy>& _enemies,
    const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
    const RandomPosFunc& _findWarpTile,
    const IsTileFreeFunc& _isTileFreeForSpawn,
    const SpawnEnemyFunc& _spawnEnemyAt,
    EventBus* _eventBus)
{
    for (auto& trap : mTraps)
    {
        if (trap.isActive() && trap.getPos() == _pos)
        {
            trap.reveal();
            triggerTrapEffect(
                trap,
                _player,
                _enemies,
                _floor,
                _findWarpTile,
                _isTileFreeForSpawn,
                _spawnEnemyAt,
                _eventBus
            );
            return true;
        }
    }
    return false;
}

void TrapSystem::triggerTrapEffect(
    Trap& _trap,
    Player& _player,
    std::vector<Enemy>& _enemies,
    const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
    const RandomPosFunc& _findWarpTile,
    const IsTileFreeFunc& _isTileFreeForSpawn,
    const SpawnEnemyFunc& _spawnEnemyAt,
    EventBus* _eventBus)
{
    const Ivec2 pos = _trap.getPos();
    if (_eventBus)
    {
        _eventBus->Publish(LogMessageEvent{_player.getName() + "は " + _trap.getName() + "を 踏んでしまった！"});
        _eventBus->Publish(TrapTriggeredEvent{_trap.getType(), _trap.getName(), pos.x, pos.y});
    }

    switch (_trap.getType())
    {
    case TRAP_POISON:
        if (_player.getAbility() == ABILITY_CLEAN_BLOOD)
        {
            if (_eventBus)
            {
                _eventBus->Publish(LogMessageEvent{"しかし 清めの血が どくを防いだ！"});
            }
        }
        else
        {
            _player.applyPoison(TRAP_POISON_TURNS);
            if (_eventBus)
            {
                _eventBus->Publish(LogMessageEvent{"毒けむりを 吸いこんでしまった！"});
            }
        }
        break;

    case TRAP_SLEEP:
    {
        if (_player.getAbility() == ABILITY_NIGHT_WATCH)
        {
            if (_eventBus)
            {
                _eventBus->Publish(LogMessageEvent{"しかし 寝ずの番で ねむらなかった！"});
            }
        }
        else
        {
            const int span = std::max(1, TRAP_SLEEP_MAX_TURNS - TRAP_SLEEP_MIN_TURNS + 1);
            const int turns = TRAP_SLEEP_MIN_TURNS + (random_num(random_engine) % span);
            const bool asleep = _player.applySleep(turns);
            if (_eventBus)
            {
                _eventBus->Publish(LogMessageEvent{asleep ? "まぶたが 重くなってきた…" : "しかし ねむけを こらえた！"});
            }
        }
        break;
    }

    case TRAP_WARP:
    {
        if (_findWarpTile)
        {
            Ivec2 dest = pos;
            for (int i = 0; i < 30; ++i)
            {
                Ivec2 candidate = _findWarpTile();
                if (candidate.x >= 0 && candidate.x < FLOOR_W && candidate.y >= 0 && candidate.y < FLOOR_H &&
                    (_floor[candidate.y][candidate.x] == FLOOR || _floor[candidate.y][candidate.x] == AISLE) &&
                    candidate != pos)
                {
                    dest = candidate;
                    break;
                }
            }
            if (dest != pos)
            {
                _player.setDataPos(dest);
                _player.isMoved = false;
            }
        }
        if (_eventBus)
        {
            _eventBus->Publish(LogMessageEvent{"風に さらわれて 別の場所へ 飛ばされた！"});
        }
        break;
    }

    case TRAP_BLAST:
    {
        if (_eventBus)
        {
            _eventBus->Publish(LogMessageEvent{"火薬が 爆発した！"});
        }

        const int playerDmg = _player.applyDirectDamage(TRAP_BLAST_DAMAGE, true);
        if (_eventBus && playerDmg > 0)
        {
            _eventBus->Publish(CombatEvent{
                _trap.getName(),
                _player.getName(),
                playerDmg,
                _player.getState() == DEAD,
                false,
                true,
                pos.x,
                pos.y
            });
            _eventBus->Publish(LogMessageEvent{_player.getName() + "は " + std::to_string(playerDmg) + "の ダメージを 受けた！"});
        }

        // 隣接8マスの敵にも爆風ダメージ
        for (auto& enemy : _enemies)
        {
            if (enemy.getState() == DEAD)
            {
                continue;
            }
            const Ivec2 ePos = enemy.getDataPos();
            if (std::abs(ePos.x - pos.x) <= 1 && std::abs(ePos.y - pos.y) <= 1)
            {
                const int eDmg = enemy.applyDirectDamage(TRAP_BLAST_DAMAGE, true);
                const bool died = (enemy.getState() == DEAD);
                if (_eventBus && eDmg > 0)
                {
                    _eventBus->Publish(CombatEvent{
                        _trap.getName(),
                        enemy.getName(),
                        eDmg,
                        died,
                        false,
                        false,
                        ePos.x,
                        ePos.y
                    });
                    _eventBus->Publish(LogMessageEvent{enemy.getName() + "は 爆風で " + std::to_string(eDmg) + "の ダメージ！"});
                    if (died)
                    {
                        _eventBus->Publish(LogMessageEvent{enemy.getName() + "を 倒した！"});
                        _eventBus->Publish(EnemyDefeatedEvent{enemy.ID, enemy.getName(), enemy.EXP, ePos.x, ePos.y, enemy.getEnemyType()});
                    }
                }
            }
        }
        break;
    }

    case TRAP_SHADOW:
    {
        _trap.deactivate();
        std::vector<Ivec2> candidates;
        for (int radius = 1; radius <= 2; ++radius)
        {
            for (int dy = -radius; dy <= radius; ++dy)
            {
                for (int dx = -radius; dx <= radius; ++dx)
                {
                    if (std::max(std::abs(dx), std::abs(dy)) != radius)
                    {
                        continue;
                    }
                    Ivec2 p(pos.x + dx, pos.y + dy);
                    if (p.x < 0 || p.x >= FLOOR_W || p.y < 0 || p.y >= FLOOR_H)
                    {
                        continue;
                    }
                    if (_floor[p.y][p.x] != FLOOR && _floor[p.y][p.x] != AISLE)
                    {
                        continue;
                    }
                    if (_isTileFreeForSpawn && !_isTileFreeForSpawn(p))
                    {
                        continue;
                    }
                    candidates.push_back(p);
                }
            }
        }

        std::shuffle(candidates.begin(), candidates.end(), random_engine);
        const int span = std::max(1, TRAP_SHADOW_MAX_SPAWN - TRAP_SHADOW_MIN_SPAWN + 1);
        const int desired = TRAP_SHADOW_MIN_SPAWN + (random_num(random_engine) % span);
        const int spawnCount = std::min(desired, static_cast<int>(candidates.size()));
        for (int i = 0; i < spawnCount; ++i)
        {
            if (_spawnEnemyAt)
            {
                _spawnEnemyAt(candidates[i]);
            }
        }
        if (_eventBus)
        {
            _eventBus->Publish(LogMessageEvent{"足もとから 影が わきだした！"});
        }
        break;
    }

    case TRAP_OIL_LEAK:
    {
        const int before = _player.getOil();
        _player.setOil(before - TRAP_OIL_LEAK_AMOUNT);
        if (_eventBus)
        {
            _eventBus->Publish(LogMessageEvent{"ランタンの油が " + std::to_string(before - _player.getOil()) + " こぼれた！"});
        }
        break;
    }

    case TRAP_SKILL_SEAL:
    {
        for (int slot = 0; slot < SKILL_SLOT_COUNT; ++slot)
        {
            if (_player.getSkillSlot(slot) != SKILL_NONE)
            {
                _player.setSkillCooldown(slot, _player.getSkillCooldown(slot) + TRAP_SKILL_SEAL_TURNS);
            }
        }
        if (_eventBus)
        {
            _eventBus->Publish(LogMessageEvent{"灯技が しばらく 使えなくなった！"});
        }
        break;
    }

    case TRAP_WEB:
    {
        const bool caught = _player.applyStun(TRAP_WEB_TURNS);
        if (_eventBus)
        {
            _eventBus->Publish(LogMessageEvent{caught ? "くもの巣に からめとられた！" : "くもの巣を すぐに ふりほどいた！"});
        }
        break;
    }

    default:
        break;
    }
}

void TrapSystem::RevealAll()
{
    for (Trap& trap : mTraps)
    {
        trap.reveal();
    }
}

void TrapSystem::TickStatus(Player& _player, EventBus* _eventBus)
{
    if (_player.getState() == DEAD)
    {
        return;
    }

    if (_player.tickPoison())
    {
        const int dmg = _player.applyDirectDamage(TRAP_POISON_DAMAGE, false);
        if (_eventBus && dmg > 0)
        {
            _eventBus->Publish(LogMessageEvent{"どくで " + std::to_string(dmg) + "の ダメージを 受けた！"});
        }
        if (_player.getState() != DEAD && !_player.isPoisoned() && _eventBus)
        {
            _eventBus->Publish(LogMessageEvent{"どくが 消えた！"});
        }
    }
}

int TrapSystem::TryRevealAdjacent(Ivec2 _centerPos, int _chancePercent, EventBus* _eventBus)
{
    int revealedCount = 0;
    for (auto& trap : mTraps)
    {
        if (trap.isRevealed() || !trap.isActive())
        {
            continue;
        }
        const Ivec2 tp = trap.getPos();
        if (std::abs(tp.x - _centerPos.x) <= 1 && std::abs(tp.y - _centerPos.y) <= 1)
        {
            if ((random_num(random_engine) % 100) < _chancePercent)
            {
                trap.reveal();
                ++revealedCount;
                if (_eventBus)
                {
                    _eventBus->Publish(LogMessageEvent{trap.getName() + "を 見つけた！"});
                }
            }
        }
    }
    return revealedCount;
}

void TrapSystem::Render(SDL_Renderer* _renderer, const SDL_Rect& _camera) const
{
    if (!_renderer)
    {
        return;
    }

    for (const auto& trap : mTraps)
    {
        if (!trap.isRevealed())
        {
            continue;
        }
        SDL_Rect tileBox{
            trap.getPos().x * TILE_W,
            trap.getPos().y * TILE_H,
            TILE_W,
            TILE_H
        };
        if (AinB(tileBox, _camera))
        {
            drawTrapIcon(_renderer, trap, tileBox.x - _camera.x, tileBox.y - _camera.y);
        }
    }
}
