# GoFデザインパターン・アーキテクチャ適用メモ

このプロジェクトでは、クリーンアーキテクチャおよびGoFデザインパターンを適用し、保守性・テスタビリティ・拡張性に優れた設計に刷新しています。

## 1. State パターン (画面状態・ターン状態の管理)

### 対象:
- `src/Scene/Scene.h`
- `src/Scene/SceneManager.h`, `src/Scene/SceneManager.cpp`
- `src/Gameplay/Systems/TurnSystem.h`, `src/Gameplay/Systems/TurnSystem.cpp`

### 概要:
- **シーン管理 (`SceneManager`)**:
  - 各画面を `Scene` インターフェース（`OnEnter`, `OnExit`, `Input`, `Update`, `Output`）としてカプセル化。
  - 画面遷移時に前画面の `OnExit()` と新画面の `OnEnter()` を正しく実行するライフサイクル管理を実現。
  - グローバル変数の生書き換えに依存していた遷移をステートマシンとして一元化。
- **ターン管理 (`TurnSystem`)**:
  - `PlayerInput` → `PlayerActing` → `EnemyActing` → `FloorCleared` / `GameOver` の状態遷移を厳密に管理。
  - ダンジョンクラスの神クラス化を解消し、ターン進行の責務を独立。

## 2. Command パターン (入力とアクションのカプセル化)

### 対象:
- `src/Gameplay/Commands/ICommand.h`
- `src/Gameplay/Commands/PlayerCommands.h`

### 概要:
- キー入力に応じたキャラクターの行動（移動、前方の敵へのバンプアタック、待機・足踏み）を `ICommand` オブジェクトとしてカプセル化。
- 実行コンテキスト `DungeonContext` を通じて実行することで、`Dungeon` の入力ハンドラとゲームロジックを完全疎結合化。
- リプレイ機能やAI操作、ユニットテストへの再利用が極めて容易になりました。

## 3. Observer パターン / EventBus (イベント駆動アーキテクチャ)

### 対象:
- `src/Core/EventBus.h`
- `src/Core/GameEvents.h`
- `src/UI/Log.h`, `src/Log.cpp`

### 概要:
- 型安全な軽量 `EventBus` を導入。
- 戦闘ダメージ（`CombatEvent`）、HP回復（`HealEvent`）、レベルアップ（`LevelUpEvent`）、ログ出力（`LogMessageEvent`）などを疎結合に通知。
- UI（`Log`）やサウンドシステムがドメインロジックに直接依存せず、イベントを購読するだけで画面反映されるクリーンな構造を実現。

## 4. Strategy パターン (ダンジョン生成アルゴリズムの抽象化)

### 対象:
- `src/GenerateDungeon/DungeonGenerationStrategy.h`
- `src/4_Dungeon.cpp`

### 概要:
- 区域分割法 (`AreaDivide`) と RRA (`Random Room Assignment`) を `IDungeonGenerationStrategy` として抽象化。
- `Dungeon` は具体的な生成クラスを知らず、共通の Strategy インターフェースを通じてダンジョン生成・部屋情報取得を行います。

## 5. Factory パターン (生成責務の集約)

### 対象:
- `src/GenerateDungeon/DungeonGenerationStrategy.h` (`DungeonGenerationStrategyFactory`)
- `src/GenerateDungeon/EnemyFactory.h`

### 概要:
- シーン種別に応じたダンジョン生成Strategyの構築を Factory に集約。
- 敵キャラクターの種別選定・スプライトクリップ設定・初期座標設定を `EnemyFactory` に集約し、初期スポーンとリスポーンの重複ロジックを排除。

## 6. Service Locator / Context パターン (共通基盤の集約)

### 対象:
- `src/Core/GameContext.h`, `src/Core/GameContext.cpp`
- `src/Core/ResourceManager.h`, `src/Core/ResourceManager.cpp`

### 概要:
- レンダラー、リソースマネージャー、イベントバス、シーンマネージャーへのアクセスを `GameContext` に集約。
- 従来の散乱していた生グローバル変数を排除し、安全でクリーンな依存性注入（DI）を可能にしました。
- `ResourceManager` により、フォント・効果音・BGM のロード・キャッシュ・解放を RAII に基づいて安全に管理。`Button` や文字描画における毎フレーム生成・メモリリークも完全解消。

## 7. Template Method パターン (ダンジョン生成初期化)

### 対象:
- `src/GenerateDungeon/Generator.h`, `src/Generator.cpp`
- `src/AreaDivide.cpp`, `src/RRA.cpp`

### 概要:
- ダンジョン生成の共通初期化手順（床配列初期化、エリア初期化、部屋初期化）を `Generator::resetGenerationState()` に共通化。

## 8. アルゴリズム最適化 (AStarFinder)

### 対象:
- `src/Gameplay/Pathfinding/AStarFinder.h`, `src/Gameplay/Pathfinding/AStarFinder.cpp`
- `src/AStar.cpp`

### 概要:
- グローバル変数に依存していた従来の経路探索を、再入可能かつ安全な `AStarFinder` クラスへ刷新。
- 再帰呼び出しによるスタックオーバーフローのリスクを、`std::priority_queue` を用いた反復探索に改善。
- 逆向き計算に存在した浮動小数点多項式フィッティングを、堅牢な方向反転ロジックに置き換え。
