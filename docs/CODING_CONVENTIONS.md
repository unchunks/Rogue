# コーディング規約

卒業制作「ローグライクゲーム」（Rogue）プロジェクトのコーディング規約です。

## 言語・ビルド環境

| 項目 | 規約 |
|------|------|
| 言語 | C++17（`CMAKE_CXX_STANDARD 17`） |
| ビルド | CMake 3.15+ / Ninja 推奨 |
| 実行ファイル名 | `rogue` |
| 外部ライブラリ | SDL2, SDL2_image, SDL2_ttf, SDL2_mixer（FetchContent で自動取得） |

```bash
cmake -S . -B build -G Ninja "-DCMAKE_POLICY_VERSION_MINIMUM=3.5"
cmake --build build
```

## ディレクトリ構成

```
Rogue/
├── Ivec2.h              # 2D整数ベクトル（プロジェクトルート）
├── assets/              # 画像・フォント・音声（ビルド時に実行ファイル横へコピー）
├── src/
│   ├── main.cpp         # エントリポイント
│   ├── Game.h / Game.cpp
│   ├── Extern.cpp       # グローバル変数の定義
│   ├── 1_Start.cpp …    # シーン実装（番号付き）
│   ├── Scene/           # シーンヘッダ（1_Start.h …）
│   ├── GenerateDungeon/ # ダンジョン生成・ゲームエンティティ
│   ├── Functions/       # ユーティリティ（Util, Color, Texture 等）
│   └── UI/              # UI コンポーネント（Button, Log）
└── CMakeLists.txt
```

### モジュールの責務

- **Scene/** … 画面遷移単位。`Input` / `Update` / `Output` の3メソッドで動作
- **GenerateDungeon/** … マップ生成（区域分割法・RRA）、キャラクター、タイル、定数
- **Functions/** … リソースパス解決、色定義、テクスチャ補助
- **UI/** … ボタン、ログ表示など画面部品

## 命名規則

### クラス・型

| 種別 | 規則 | 例 |
|------|------|-----|
| クラス | PascalCase | `Game`, `Character`, `LTexture` |
| 列挙型 | UPPER_SNAKE_CASE | `SCENE`, `DIRECTION`, `CELL_TYPE` |
| 列挙値 | UPPER_SNAKE_CASE | `START`, `LEFT`, `FLOOR` |

### 変数

| 種別 | 規則 | 例 |
|------|------|-----|
| メンバ変数 | `m` 接頭辞（推奨） | `mIsRunning`, `mBox`, `mState` |
| グローバル変数 | `g` 接頭辞 | `gRenderer`, `gWindow`, `gNowScene` |
| 関数引数 | `_` 接頭辞 | `_x`, `_tiles`, `_opponent` |
| 定数 | `constexpr` + UPPER_SNAKE_CASE | `TILE_W`, `PLAYER_HP`（`Const.h` に集約） |
| ローカル変数 | camelCase または snake_case | `front`, `hp_bar`, `floor_num` |

> 既存コードには `nowHP`, `isMoved` など `m` 接頭辞のないメンバも残っています。新規追加時は `m` 接頭辞を優先し、既存クラス内では周囲のスタイルに合わせてください。

### 関数・メソッド

| 種別 | 規則 | 例 |
|------|------|-----|
| メソッド | camelCase | `move()`, `setDataPos()`, `onTileCenter()` |
| ゲッター | `get` + PascalCase | `getDataPos()`, `getMaxHP()` |
| セッター | `set` + PascalCase | `setDir()`, `setState()` |
| シーン処理 | PascalCase（先頭大文字） | `Input()`, `Update()`, `Output()` |

### ファイル

| 種別 | 規則 | 例 |
|------|------|-----|
| シーンヘッダ | `Scene/<番号>_<名前>.h` | `Scene/4_Dungeon.h` |
| シーン実装 | `src/<番号>_<名前>.cpp` | `4_Dungeon.cpp` |
| その他 | クラス名と一致 | `Character.h`, `Character.cpp` |

## ヘッダファイル

- インクルードガードは `#pragma once` を使用する
- ヘッダは `.h`、実装は `.cpp`
- インクルード順序:
  1. 標準ライブラリ（`<vector>`, `<string>` 等）
  2. SDL 系（`<SDL.h>`, `<SDL_image.h>` 等）
  3. プロジェクト内ヘッダ

```cpp
#pragma once

#include <vector>
#include <string>

#include <SDL.h>

#include "GenerateDungeon/Const.h"
```

## コーディングスタイル

### ブレース・インデント

- 関数の開きブレースは次の行に置く（Allman スタイル）
- `switch` の `case` ラベルはインデントする
- 既存ファイルのタブ/スペース混在は、編集時に周囲に合わせる

```cpp
bool Character::move(std::vector<Tile> _tiles, const std::vector<Character>& _otherCharacters)
{
    switch (mDir)
    {
    case LEFT:
        mBox.x -= CHAR_VEL;
        break;
    case RIGHT:
        mBox.x += CHAR_VEL;
        break;
    default:
        break;
    }
    return false;
}
```

### 座標系

プロジェクトでは2種類の座標を使い分ける。

| 種類 | 説明 | 取得・設定 |
|------|------|-----------|
| データ系座標 | タイル単位（0〜FLOOR_W-1） | `getDataPos()`, `setDataPos()` |
| 画像系座標 | ピクセル単位 | `getImagePos()`, `setImagePos()` |

タイル中心判定は `onTileCenter()` を使う。

### グローバル変数

SDL 関連のグローバルは `Extern.cpp` で定義し、使用箇所で `extern` 宣言する。

```cpp
// Extern.cpp
SDL_Renderer *gRenderer;

// 使用ファイル
extern SDL_Renderer *gRenderer;
```

### リソース読み込み

アセットパスは `resource_path()` を使う（AppImage / 通常実行の両対応）。

```cpp
TTF_OpenFont(resource_path("JF-Dot-K14.ttf").c_str(), 30);
```

### コメント

- 公開 API には Doxygen 形式（`/// @brief`）を推奨
- 処理の意図が分かりにくい箇所は日本語コメントで補足
- デバッグ用のコメントアウトログは `// SDL_Log(...)` 形式で残してよい

```cpp
/// @brief データ系座標を返す
Ivec2 getDataPos() const;
```

### エラーハンドリング

- SDL 初期化・リソース読み込み失敗時は `SDL_Log()` で記録し、`false` を返す
- ユーザー向けメッセージは `Log` クラス（UI）経由で表示

## シーンアーキテクチャ

各シーンは以下のライフサイクルに従う。

```cpp
class Dungeon
{
public:
    void Input(SDL_Event event);  // 入力処理
    void Update();                // 状態更新
    void Output();                // 描画
};
```

`Game` クラスが `SCENE` 列挙型（`gNowScene`）でシーン遷移を管理する。

## ゲーム定数

マジックナンバーは `src/GenerateDungeon/Const.h` に集約する。

- 画面サイズ: `SCREEN_WIDTH`, `SCREEN_HEIGHT`
- タイルサイズ: `TILE_W`, `TILE_H`
- キャラクターステータス: `PLAYER_HP`, `DEKA_HP` 等
- フレームレート: `FPS`, `SPF`

## 変更時の注意

- `CMakeLists.txt` の `file(GLOB_RECURSE SOURCES "src/*.cpp")` により、`src/` 以下の新規 `.cpp` は自動でビルド対象になる
- `assets/` への追加ファイルはビルド後に実行ファイル横へコピーされる
- 既知の既存バグ（壁の中に敵が湧く等）は README に記載済み。修正時は影響範囲を確認すること
- テストターゲットは現在コメントアウトされている

## コミット・PR

- コミットメッセージは変更の目的（why）を簡潔に記述する
- 無関係なリファクタリングやフォーマット変更は機能変更と分けてコミットする
