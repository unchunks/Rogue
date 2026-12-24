#pragma once

#include <vector>

#include "Ivec2.h"
#include "Core/EventBus.h"
#include "Gameplay/Skills/Skill.h"
#include "GenerateDungeon/Const.h"
#include "GenerateDungeon/Enemy.h"
#include "GenerateDungeon/Enum.h"
#include "GenerateDungeon/Partner.h"
#include "GenerateDungeon/Player.h"

/// @brief 灯技の実行・範囲判定・追加効果適用を担当するシステム
class SkillSystem
{
public:
    /// @brief プレイヤーが指定スロットの灯技を実行する
    /// @return ターンを消費した場合は true（クールダウン中や無効スロットなら false）
    static bool ExecutePlayerSkill(
        int _slotIndex,
        Player& _player,
        std::vector<Enemy>& _enemies,
        const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
        EventBus* _eventBus = nullptr,
        std::vector<Partner>* _partners = nullptr
    );

    /// @brief 味方（灯守またはパートナー）が指定スロットの灯技を実行する
    static bool ExecuteAllySkill(
        int _slotIndex,
        Character& _user,
        Character& _leader,
        std::vector<Partner>* _partners,
        std::vector<Enemy>& _enemies,
        const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
        EventBus* _eventBus = nullptr,
        bool _suppressMissLog = false
    );

    /// @brief 敵が対象（プレイヤーまたはパートナー）へ射程内の灯技を確率実行する
    /// @return 灯技を実行した場合は true
    static bool TryExecuteEnemySkill(
        Enemy& _enemy,
        Character& _target,
        const std::vector<Enemy>& _allEnemies,
        const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
        EventBus* _eventBus = nullptr
    );

    /// @brief 敵が射程内にいる場合、確率で灯技を実行する（既存互換オーバーロード）
    static bool TryExecuteEnemySkill(
        Enemy& _enemy,
        Player& _player,
        const std::vector<Enemy>& _allEnemies,
        const CELL_TYPE _floor[FLOOR_H][FLOOR_W],
        EventBus* _eventBus = nullptr
    );

    /// @brief 灯技が届くマスを返す（直線は壁で止まり、貫通しないものは最初の敵で止まる）
    static std::vector<Ivec2> ReachedTiles(
        const SkillData& _skill,
        Ivec2 _origin,
        DIRECTION _dir,
        const std::vector<Enemy>& _enemies,
        const CELL_TYPE _floor[FLOOR_H][FLOOR_W]
    );

    /// @brief 指定タイルが歩行可能か判定する
    static bool IsWalkableTile(const CELL_TYPE _floor[FLOOR_H][FLOOR_W], Ivec2 _pos);

    /// @brief 方向ベクトルを返す
    static Ivec2 DirectionOffset(DIRECTION _dir);
};
