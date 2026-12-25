#include "Scene/3_DungeonMenu.h"
#include "Core/AudioSystem.h"
#include "GenerateDungeon/Enemy.h"
#include "Meta/MetaSession.h"
#include "Render3D/Renderer3D.h"
#include "Render3D/Stages3D.h"
#include "UI/TextCache.h"

extern SDL_Renderer *gRenderer;
extern TTF_Font *gFontN;
extern TTF_Font *gFontB;
extern SCENE gNowScene;

const int BUTTON_W = 280;
const int BUTTON_H = 66;

DungeonMenu::DungeonMenu()
{
    LoadData();

    mAreaDivide.setCallback([]() {
        AudioSystem::Instance().Play("ui_depart");
        gNowScene = SCENE::DUNGEON_AREA_DIVIDE;
    });

    mRRA.setCallback([]() {
        AudioSystem::Instance().Play("ui_depart");
        gNowScene = SCENE::DUNGEON_RRA;
    });

    mAreaDivide.create(
        gRenderer,
        (SCREEN_WIDTH / 2 - BUTTON_W) / 2,
        360,
        BUTTON_W,
        BUTTON_H,
        "1 : 石畳の道",
        gFontN,
        Color::SDL_blue,
        Color::SDL_white);

    mRRA.create(
        gRenderer,
        (SCREEN_WIDTH * 1.5 - BUTTON_W) / 2,
        360,
        BUTTON_W,
        BUTTON_H,
        "2 : けもの道",
        gFontN,
        Color::SDL_blue,
        Color::SDL_white);
}

DungeonMenu::~DungeonMenu()
{
    mBgTexture.free();
}

void DungeonMenu::OnEnter()
{
    mAreaDivide.release();
    mRRA.release();
    mSelected = 0;
}

void DungeonMenu::LoadData()
{
    mBgTexture.loadFromFile(resource_path("bg_dungeon_menu.png"));
}

void DungeonMenu::Input(SDL_Event event)
{
    const SDL_Keycode key = event.key.keysym.sym;
    const int before = mSelected;
    if (event.type == SDL_KEYDOWN && (key == SDLK_LEFT || key == SDLK_a || key == SDLK_1))
    {
        mSelected = 0;
    }
    else if (event.type == SDL_KEYDOWN && (key == SDLK_RIGHT || key == SDLK_d || key == SDLK_2))
    {
        mSelected = 1;
    }
    else if (key == SDLK_RETURN && mSelected == 1)
    {
        event.key.keysym.sym = SDLK_2; // 選んでいる方で決定する
    }
    if (mSelected != before)
    {
        AudioSystem::Instance().Play("ui_cursor");
    }
    Stages3D::Instance().setSelection(mSelected);

    if (event.type == SDL_KEYDOWN)
    {
        switch (event.key.keysym.sym)
        {
        case SDLK_1:
        case SDLK_RETURN:
            mAreaDivide.press();
            break;
        case SDLK_2:
            mRRA.press();
            break;
        case SDLK_ESCAPE:
            AudioSystem::Instance().Play("ui_cancel");
            gNowScene = SCENE::HOME;
            break;
        default:
            break;
        }
        return;
    }

    if (event.type == SDL_KEYUP)
    {
        switch (event.key.keysym.sym)
        {
        case SDLK_1:
        case SDLK_RETURN:
            if (mAreaDivide.isPressed)
            {
                mAreaDivide.release();
                mAreaDivide.trigger();
            }
            break;
        case SDLK_2:
            if (mRRA.isPressed)
            {
                mRRA.release();
                mRRA.trigger();
            }
            break;
        default:
            break;
        }
    }
}

void DungeonMenu::Update()
{
}

void DungeonMenu::renderOverlay() const
{
    TextCache& text = TextCache::Instance();
    const auto& offer = MetaSession::Instance().getSelectedOffer();
    const int center = SCREEN_WIDTH / 2;
    const auto num = [](int _v) { return std::to_string(_v); };
    const Errand errand = MetaSession::Instance().getErrand();
    drawGlassPanel(gRenderer, {center - 300, 16, 600, errand.isActive() ? 156 : 122}, {255, 214, 110, 225}, 175);
    text.draw(gRenderer, "出撃準備  ―  " + offer.client + "の依頼", center, 24, {150, 226, 255, 255}, 14, false, TextCache::CENTER);
    text.draw(gRenderer, offer.title, center, 42, {255, 232, 140, 255}, 28, true, TextCache::CENTER);
    const auto& traits = offer.mission.getTraits();
    text.draw(gRenderer, traits.endless
            ? "帰り糸で 帰るまで、どこまでも下りる   1階ごとに " + num(traits.turnsPerFloor) + "ターン"
            : "迷い子 " + num(offer.mission.getRescueTarget()) + "人   全" + num(offer.mission.getFloorCount()) + "階   制限 " + num(offer.mission.getTurnLimit()) + "ターン",
        center, 82, {235, 244, 255, 255}, 14, false, TextCache::CENTER);
    const std::string boss = traits.bossRush ? "番人たちが 階ごとに待っている"
        : traits.boss != ENEMY_TYPE_NUMBER ? "最下階に " + Enemy::GetSpec(traits.boss).name + "の気配"
        : traits.endless ? "五階ごとに 主の気配" : "主の気配は ない";
    text.draw(gRenderer, boss, center, 108, traits.boss != ENEMY_TYPE_NUMBER || traits.bossRush || traits.endless ? SDL_Color{255, 140, 124, 255} : SDL_Color{150, 240, 170, 255}, 14, false, TextCache::CENTER);

    if (errand.isActive())
    {
        fillRect(gRenderer, center - 280, 132, 560, 1, {255, 214, 110, 120});
        text.draw(gRenderer, "ことづて「" + errand.getText() + "」  お礼 " + num(errand.getReward()) + "ルク", center, 142, {255, 222, 150, 255}, 14, false, TextCache::CENTER);
    }

    const char* names[2] = {"石畳の道", "けもの道"};
    const char* notes[2] = {"整った部屋と 通路がつづく", "迷路のように 入り組んでいる"};
    for (int i = 0; i < 2; ++i)
    {
        const bool chosen = i == mSelected;
        const bool pressed = (i == 0 ? mAreaDivide : mRRA).isPressed;
        const SDL_Rect card = {i == 0 ? 64 : SCREEN_WIDTH - 64 - 330, 516 + (pressed ? 3 : 0), 330, 84};
        drawGlassPanel(gRenderer, card, chosen ? SDL_Color{255, 222, 110, 250} : SDL_Color{96, 122, 170, 190}, chosen ? 195 : 130);
        const Uint8 alpha = chosen ? 255 : 165;
        text.draw(gRenderer, num(i + 1), card.x + 26, card.y + 15, chosen ? SDL_Color{255, 222, 110, 255} : SDL_Color{160, 180, 215, 255}, 28, true, TextCache::CENTER, alpha);
        text.draw(gRenderer, names[i], card.x + 50, card.y + 15, {255, 255, 255, 255}, 28, true, TextCache::LEFT, alpha);
        text.draw(gRenderer, notes[i], card.x + card.w / 2, card.y + 56, {206, 222, 246, 255}, 14, false, TextCache::CENTER, alpha);
    }
    text.draw(gRenderer, "[←][→]道をえらぶ   [Enter]出発   [Esc]宿へもどる", center, 626, {214, 228, 250, 255}, 14, false, TextCache::CENTER, 220);
}

void DungeonMenu::Output()
{
    // 3D表示のときは、景色はすでに描かれている
    if (!Renderer3D::Active() && mBgTexture.getTexture())
    {
        const SDL_Rect bgRect = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
        SDL_RenderCopy(gRenderer, mBgTexture.getTexture(), nullptr, &bgRect);
        fillRect(gRenderer, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, {8, 12, 24, 60});
    }
    renderOverlay();
}

void DungeonMenu::PlayMusic()
{
}
