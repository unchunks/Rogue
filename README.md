<img src="https://img.shields.io/badge/-C++-00599C.svg?logo=cplusplus&style=plastic"> [![Downloads](https://img.shields.io/github/downloads/unchunks/Rogue/total)](https://github.com/unchunks/Rogue/releases) [![Releases](https://img.shields.io/github/v/release/unchunks/Rogue?sort=semver&style=flat-square)](https://github.com/unchunks/Rogue/releases)

# ヨモシビ ― 灯守りたちと 底なしの夜 ―

卒業制作として作っている、SDL2を使ったC++製のローグライクゲームです。
灯守（ひもり）になって、自動生成される影の土地へ入り、迷い子を見つけて連れて帰ります。
画面は、OpenGL 3.3の自作レンダラーで描くボクセル3Dです。

![タイトル画面](sample/title.jpg)

## 目次

- [ダウンロードして遊ぶ](#ダウンロードして遊ぶ)
- [ゲーム内容](#ゲーム内容)
- [操作方法](#操作方法)
- [ボクセル3D表示](#ボクセル3d表示)
- [ダンジョン生成方法](#ダンジョン生成方法)
- [影・仲間・道具のデータ](#影仲間道具のデータ)
- [必要環境](#必要環境)
- [CMakeでのコンパイル・実行方法](#cmakeでのコンパイル実行方法)
- [Makefileでのコンパイル・実行方法](#makefileでのコンパイル実行方法)
- [テスト](#テスト)
- [ディレクトリ構成](#ディレクトリ構成)
- [設計メモ](#設計メモ)
- [既知の注意点](#既知の注意点)
- [クレジット](#クレジット)

## ダウンロードして遊ぶ

[リリースページ](https://github.com/unchunks/Rogue/releases/latest)から、使っているOSのファイルをダウンロードします。インストールは要りません。

### Windows 10 / 11（64ビット）

1. `Yomoshibi-2.1.0-win64.zip` をすべて展開します。
2. `rogue.exe` をダブルクリックします。

署名のないソフトなので、初回にWindowsの警告が出ることがあります。

### Linux（x86_64）

glibc 2.38以降が必要です（Ubuntu 24.04、Debian 13、Fedora 39以降など）。

```sh
tar xzf Yomoshibi-2.1.0-linux-x86_64.tar.gz
./Yomoshibi-2.1.0-linux-x86_64/yomoshibi.sh
```

WSLのAMD GPUで動かすときは、英数字だけのフォルダーに置いてください。日本語を含むフォルダーでは、WSL用ドライバーの不具合で起動直後に落ちます。

### セーブデータ

`save.dat` が実行ファイルと同じフォルダーに作られるので、書き込みできる場所に展開してください。
新しい版に移るときは、`save.dat` を新しいフォルダーにコピーします。

## ゲーム内容

世界観、用語、すべての数値は [docs/GAME_DESIGN.md](docs/GAME_DESIGN.md) にまとめています。

- 依頼は12種類です。土地は10種類あり、見た目も、出てくる影も違います。
- 影（敵）は18種、主（ボス）は7体、仲間は12種、灯技は30種、気質は16種、道具は24種です。
- 制限ターンとランタンの油が尽きる前に迷い子を全員見つけ、主がいれば倒すと、依頼を果たせます。
- 階ごとに「夜模様」が変わります。濃い霧の夜、影の眠る大広間、休み場など9種類あり、進み方が変わります。
- 迷い子を見つけたり、名うての影を倒したりすると、「もらい火」を3つの中から1つ選べます。組み合わせで、その冒険の戦い方が変わります。
- 行商人や祠などの寄り道の場所、ともすと道がわかる道灯、依頼主からの「ことづて」もあります。
- 「底なしの夜」では、どこまで深く降りられるかに挑めます。
- 宿では、よろず屋で道具を買い、工房で装備を良くし、手帳で出会った影や仲間を読み返せます。

![ダンジョン](sample/dungeon.jpg)

### バトル・成長システム

- ターン制で進行します。灯守が1回行動すると、続いて仲間と影が行動します。
- 移動先に影がいる方向へ進もうとすると攻撃になります。
- ダメージの基本は次の式です。これに0.85〜1.15倍のばらつき、会心の一撃、灯技の倍率、気質の効果が加わります。

```text
ダメージ = 攻撃側のSTR - (防御側のVIT / 2)
```

  - 計算結果が0以下の場合でも、ダメージは最低1になります。
- 油が残っていれば、動かなかったターンか、3ターンごとにHPが1回復します。
- 影を倒すと、別の影がダンジョン内に現れます。主は一度倒すと現れません。
- 主は力を溜めてから大技を放ちます。赤く光る床から離れるとよけられます。光る床の形は、主ごとに違います。
- 倒れるか時間が切れると依頼は失敗になり、持っているルクが半分になります。

### レベルアップ

プレイヤーは以下のEXPでレベルアップします。

```text
必要EXP = 現在のレベル * 100
```

例:

- Lv.1 → Lv.2: 100EXP
- Lv.2 → Lv.3: 200EXP
- Lv.3 → Lv.4: 300EXP

レベルアップすると、以下のようにステータスが上昇します。

| 項目 | 上昇量 |
|---|---:|
| 最大HP | +10 |
| ATK(STR) | +2 |
| DEF(VIT) | +2 |

レベルアップ時は、上昇分だけ現在HPも回復します。

## 操作方法

### 全体

| キー | 内容 |
|---|---|
| `Esc` | メニューを閉じる・前の画面へ戻る。戻る先がなければゲーム終了 |
| `F3` | 画面スタイルの切り替え（HD / ドット / ブラウン管 / 2D） |
| `F11` | 全画面表示の切り替え |
| `F12` | スクリーンショットを `screenshots/` に保存 |

`F3`・`F11`・`F12` は3D表示のときに使えます。

### スタート画面

| キー | 内容 |
|---|---|
| `Enter` / `S` | ゲーム開始 |

### ホーム画面

| キー | 内容 |
|---|---|
| `↑` / `↓`、`1`〜`9` | 依頼を選ぶ |
| `Enter` | ダンジョンメニューへ移動 |
| `P` | なかま編成 |
| `K` | 灯技・気質の変更 |
| `B` | よろず屋（道具を買う） |
| `U` | 灯火の工房（装備を良くする） |
| `J` | 灯守の手帳（影・仲間・記録を見る） |

### ダンジョンメニュー

| キー | 内容 |
|---|---|
| `←` / `1` | 「石畳の道」（区域分割法）を選ぶ |
| `→` / `2` | 「けもの道」（RRA）を選ぶ |
| `Enter` | 選んだダンジョンを開始 |
| `Esc` | ホーム画面へ戻る |

2D表示では、`1` / `2` を押すとそのまま開始します。

### ダンジョン内

| キー | 内容 |
|---|---|
| `W` / `↑` | 上へ移動 |
| `A` / `←` | 左へ移動 |
| `S` / `↓` | 下へ移動 |
| `D` / `→` | 右へ移動 |
| `Shift` + 移動キー | その場で向きだけを変える（ターンは進まない） |
| `1`〜`4` | 灯技を使う |
| `K` | 灯技を確かめる（ターンは進まない） |
| `F` | まわりをさぐる |
| `Space` | その場でターン経過 |
| `I` | もちものを開く |
| `M` | 地図を開く・閉じる（3D表示のみ） |
| マウスホイール | カメラを近づける・遠ざける（3D表示のみ） |

3D表示では、移動キーを押しっぱなしにすると続けて歩きます。影の手前では止まります。

灯技を確かめる画面では、威力・効きめ・待ちターンと、届くマス、いまの向きで当たる敵の数がわかります。

| キー | 内容 |
|---|---|
| `1`〜`4` | 見る灯技を選ぶ |
| 移動キー | 向きを変える |
| `Enter` / `Space` | 選んでいる灯技を使う |
| `K` / `Esc` | 閉じる |

### クリア・ゲームオーバー画面

| キー | 内容 |
|---|---|
| `1` | ホーム画面へ戻る |
| `2` | ダンジョンメニューへ戻る |

## 音

曲17と短い曲2、効果音102は、すべてコードで合成しています。土地ごと、主との戦い、ヨナカとの戦いで曲が変わり、効果音は起きた場所に合わせて左右と大きさが変わります。

作り直すときは、libvorbis と libogg を入れてから次を実行します（全部で約20秒）。

```sh
cmake --build build --target bake_audio
build/bake_audio assets          # すべて作り直す
build/bake_audio assets boss     # 名前に boss を含むものだけ作る
```

## ボクセル3D表示

地形・キャラクター・小物はすべてコードで組み立てたボクセルです。外部の3Dモデルは使っていません。

- 影、間接光、水面や氷の映り込み、霧と光の筋を、ボクセル空間のレイトレーシングで計算します。
- 光は1ボクセルごとに計算するので、立体でもドット絵のような質感になります。
- ダンジョンは依頼に応じて、森・遺跡・湿原・火山・氷の回廊・聖域・砂の都・胞子の谷・大時計・夜の底の見た目に変わります。
- `F3` で、ドット絵風、ブラウン管風、見下ろした2D表示に切り替えられます。
- GPUの負荷が高いときは、描画解像度を自動で下げます。
- 文字、メニュー、2D表示も、GPUで描きます。GPUの画像を2Dの描画と共有できない環境では、その部分だけ自動でCPUの描画に切り替えます。
- OpenGL 3.3が使えない環境では、自動で2D表示になります。

シェーダーは `assets/shaders/`、描画処理は `src/Render3D/` にあります。

## ダンジョン生成方法

このゲームでは2種類のダンジョン生成方式を選べます。

| 生成方法 | 内容 |
|---|---|
| 石畳の道（区域分割法） | マップ全体を複数の区域に分割し、各区域に部屋と通路を作る方式です。 |
| けもの道（RRA） | Random Room Assignmentの略です。ランダムに部屋を配置し、部屋同士を通路で接続します。 |

## 影・仲間・道具のデータ

能力値、灯技、気質、道具、罠の一覧は [docs/GAME_DESIGN.md](docs/GAME_DESIGN.md) にあります。

灯守は `HP 100 / STR 20 / VIT 20` から始まります。影はダンジョン内に同時に8体まで現れます。

### 2D表示用の画像

2D表示の床や壁は、画像ファイルではなく、3D表示と同じ地形を見下ろして描いたドット絵です。階に入るたびにその場で作るので、川や橋、部屋の飾りは、3D表示と同じ場所に出ます（GPUで描く `src/Render3D/TileShader.cpp` と、使えない環境用の `src/Render3D/TileBaker.cpp`）。

2D表示で使うキャラクターの絵（`assets/characters.png` など）は、3Dモデルから書き出したものです。
モデルを変えたときは、次のコマンドで作り直します。最初の9種の影だけは、手描きの `assets/character.png` をそのまま写します。

```sh
cmake --build build --target bake_sprites
build/bake_sprites assets
```

## 必要環境

### ゲーム本体のビルドに必要なもの

- C++17対応コンパイラ
- CMake 3.15以上
- SDL2
- SDL2_image
- SDL2_ttf
- SDL2_mixer

### テストのみ実行する場合

テストは `tests/include` 以下の簡易SDLスタブを使うため、SDL2開発ライブラリが無い環境でも一部ビルドできます。

## CMakeでのコンパイル・実行方法

推奨はCMakeを使ったビルドです。

### Windows / MSYS2 UCRT64 の例

MSYS2 UCRT64シェルを開き、必要なパッケージをインストールします。

```sh
pacman -S --needed \
  mingw-w64-ucrt-x86_64-gcc \
  mingw-w64-ucrt-x86_64-cmake \
  mingw-w64-ucrt-x86_64-ninja \
  mingw-w64-ucrt-x86_64-SDL2 \
  mingw-w64-ucrt-x86_64-SDL2_image \
  mingw-w64-ucrt-x86_64-SDL2_ttf \
  mingw-w64-ucrt-x86_64-SDL2_mixer \
  mingw-w64-ucrt-x86_64-pkgconf
```

### Linux / Ubuntu系の例

```sh
sudo apt install cmake g++ ninja-build \
  libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev libsdl2-mixer-dev
```

### 通常ビルド

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

ビルド後、実行ファイルの隣に `assets` ディレクトリが自動コピーされます。

実行:

```sh
./build/rogue
```

WindowsのNinja/Makefiles系ジェネレータでは通常以下です。

```powershell
.\build\rogue.exe
```

Visual Studioなどのマルチ構成ジェネレータでは、以下のように構成名の下に出力される場合があります。

```powershell
.\build\Debug\rogue.exe
```

### CMake Presets を使う場合

CMake 3.21以上かつNinjaが利用できる環境では、同梱の `CMakePresets.json` を使えます。

Debugビルド:

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

Releaseビルド:

```sh
cmake --preset release
cmake --build --preset release
```

SDL2なしでテストだけ確認する場合:

```sh
cmake --preset tests-only
cmake --build --preset tests-only
ctest --preset tests-only
```

### CMakeオプション

| オプション | 既定値 | 内容 |
|---|---:|---|
| `ROGUE_BUILD_GAME` | `ON` | ゲーム本体をビルドします。 |
| `ROGUE_BUILD_TESTS` | `BUILD_TESTING` に依存 | テストをビルドします。 |
| `ROGUE_COPY_ASSETS` | `ON` | ビルド後に `assets` を実行ファイル横へコピーします。 |

例:

```sh
cmake -S . -B build-tests -DROGUE_BUILD_GAME=OFF -DROGUE_BUILD_TESTS=ON
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

## Makefileでのコンパイル・実行方法

LinuxやMSYS2など、`make` と `sdl2-config` が使える環境ではMakefileも利用できます。

### 通常ビルド

```sh
make link
```

実行:

```sh
./rogue
```

### ビルドしてそのまま実行

```sh
make do
```

### Releaseビルド

```sh
make release
```

### デバッグビルド

```sh
make debug
```

### クリーン

```sh
make clean
```

## テスト

### CMake

```sh
cmake -S . -B build-tests -DROGUE_BUILD_GAME=OFF -DROGUE_BUILD_TESTS=ON
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

または:

```sh
cmake --preset tests-only
cmake --build --preset tests-only
ctest --preset tests-only
```

### Makefile

```sh
make test
```

プレイヤー関連テストのみ:

```sh
make test_player
```

## ディレクトリ構成

```text
.
├── assets/                 # ゲームで使用する画像・音声・フォントなど
├── docs/                   # 設計メモなど
├── sample/                 # README用サンプル画像
├── src/                    # ゲーム本体ソース
│   ├── Functions/          # 汎用関数・ユーティリティ
│   ├── GenerateDungeon/    # ダンジョン生成、キャラクター、敵、タイルなど
│   ├── Render3D/           # ボクセル3Dの描画、地形・キャラクターの生成
│   ├── Scene/              # 画面・シーン
│   └── UI/                 # ボタン、ログ、ダンジョン中の情報表示
├── tests/                  # テストコードとSDLスタブ
├── tools/                  # 画像・曲・効果音を作り直す道具
├── CMakeLists.txt          # CMakeビルド設定
├── CMakePresets.json       # CMakeプリセット
├── Makefile                # Makefileビルド設定
└── README.md
```

## 設計メモ

GoFデザインパターンを意識した設計メモは以下にまとめています。

- [docs/DesignPatterns.md](docs/DesignPatterns.md)
- [docs/GAME_DESIGN.md](docs/GAME_DESIGN.md)（世界観とゲームの数値）

現在、主に以下のパターンを意識しています。

- Strategy
- Factory
- State
- Template Method

## サンプル画像

![主との戦い](sample/boss.jpg)

![夜の底](sample/abyss.jpg)

## 既知の注意点

- 実行には `assets` ディレクトリが必要です。CMakeビルドでは自動コピーされます。
- Makefileは `sdl2-config` を利用するため、環境によってはCMakeの方が簡単です。
- Windows環境では、生成された `.exe` がアプリケーション制御ポリシーにより実行ブロックされる場合があります。
- 以前のREADMEに「たまに壁の中に敵が湧きます」と記載がありました。現在の実装では床・通路・階段上にスポーンする判定がありますが、生成結果や当たり判定まわりは引き続き確認が必要です。

## クレジット

- 曲と効果音（`assets/music/`、`assets/sound/`）: すべてこのゲームのためにコード（`tools/audio/`）で合成したもの
- v2.0.0 までの音楽（`assets/dungeon.ogg`。今は使っていない）: [Loop - House In a Forest](https://opengameart.org/content/loop-house-in-a-forest) by HorrorPen（[CC BY 3.0](https://creativecommons.org/licenses/by/3.0/)）
- フォント（`assets/JF-Dot-K14.ttf`、`assets/JF-Dot-K14B.ttf`）: JF Dot K14（橘浩志、今村俊幸 / [自家製フォント工房](http://jikasei.me/)、パブリックドメイン）

配布版に同梱しているライブラリとライセンスは、配布ファイルの `CREDITS.txt` と `licenses` フォルダーにあります。
