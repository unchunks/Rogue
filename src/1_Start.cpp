#include "Scene/1_Start.h"

#include <cmath>
#include "Render3D/Renderer3D.h"
#include "UI/TextCache.h"

extern SDL_Renderer *gRenderer;
extern TTF_Font *gFontN;
extern TTF_Font *gFontB;
extern Mix_Chunk* gClickEffect;
extern SCENE gNowScene;

const int BUTTON_W = 460;
const int BUTTON_H = 68;

namespace
{
void renderCenteredOutlined(SDL_Renderer* _renderer, TTF_Font* _font, const std::string& _text, int _y, SDL_Color _color)
{
    if (!_renderer || !_font || _text.empty())
    {
        return;
    }

    SDL_Surface* shadowSurf = TTF_RenderUTF8_Blended(_font, _text.c_str(), {10, 14, 26, 255});
    if (shadowSurf)
    {
        SDL_Texture* shadowTex = SDL_CreateTextureFromSurface(_renderer, shadowSurf);
        if (shadowTex)
        {
            const int x = (SCREEN_WIDTH - shadowSurf->w) / 2;
            SDL_Rect s1 = {x + 3, _y + 3, shadowSurf->w, shadowSurf->h};
            SDL_Rect s2 = {x - 2, _y + 2, shadowSurf->w, shadowSurf->h};
            SDL_RenderCopy(_renderer, shadowTex, nullptr, &s1);
            SDL_RenderCopy(_renderer, shadowTex, nullptr, &s2);
            SDL_DestroyTexture(shadowTex);
        }
        SDL_FreeSurface(shadowSurf);
    }

    SDL_Surface* surf = TTF_RenderUTF8_Blended(_font, _text.c_str(), _color);
    if (surf)
    {
        SDL_Texture* tex = SDL_CreateTextureFromSurface(_renderer, surf);
        if (tex)
        {
            SDL_Rect dst = {(SCREEN_WIDTH - surf->w) / 2, _y, surf->w, surf->h};
            SDL_RenderCopy(_renderer, tex, nullptr, &dst);
            SDL_DestroyTexture(tex);
        }
        SDL_FreeSurface(surf);
    }
}
} // namespace

Start::Start()
{
    LoadData();

    mStartButton.setCallback([]() {
        if (gClickEffect) Mix_PlayChannel(-1, gClickEffect, 0);
        gNowScene = SCENE::HOME;
    });

    mStartButton.create(
        gRenderer,
        (SCREEN_WIDTH - BUTTON_W) / 2,
        498,
        BUTTON_W,
        BUTTON_H,
        "S / Enter : ぼうけんを はじめる",
        gFontN ? gFontN : gFontB,
        Color::SDL_blue,
        Color::SDL_white
    );
}

Start::~Start()
{
    mBgTexture.free();
    mEmblemTexture.free();
    if (mTitleFont)
    {
        TTF_CloseFont(mTitleFont);
        mTitleFont = nullptr;
    }
    if (mSubFont)
    {
        TTF_CloseFont(mSubFont);
        mSubFont = nullptr;
    }
}

void Start::OnEnter()
{
    mStartButton.release();
}

void Start::LoadData()
{
    mBgTexture.loadFromFile(resource_path("bg_title.png"));
    mEmblemTexture.loadFromFile(resource_path("rescue_emblem.png"));
    mTitleFont = TTF_OpenFont(resource_path("JF-Dot-K14B.ttf").c_str(), 54);
    mSubFont = TTF_OpenFont(resource_path("JF-Dot-K14B.ttf").c_str(), 28);
}

void Start::Input(SDL_Event event)
{
    const bool isConfirmKey = (event.key.keysym.sym == SDLK_s || event.key.keysym.sym == SDLK_RETURN || event.key.keysym.sym == SDLK_SPACE);
    if (event.type == SDL_KEYDOWN)
    {
        if (isConfirmKey)
        {
            mStartButton.press();
        }
        return;
    }

    if (event.type == SDL_KEYUP && isConfirmKey && mStartButton.isPressed)
    {
        mStartButton.release();
        mStartButton.trigger();
    }
}

void Start::Update()
{
}

void Start::Output()
{
    const Uint32 ticks = SDL_GetTicks();
    if (Renderer3D::Active())
    {
        // 題字は3Dの立体ロゴが受け持つので、副題と操作だけを重ねる
        TextCache& text = TextCache::Instance();
        const int center = SCREEN_WIDTH / 2;
        text.draw(gRenderer, "― 時の救助隊 ―", center, 196, {176, 244, 255, 255}, 28, true, TextCache::CENTER);
        const Uint8 pulse = static_cast<Uint8>(mStartButton.isPressed ? 255.0 : 178.0 + 77.0 * std::sin(ticks * 0.0042));
        drawGlassPanel(gRenderer, {center - 190, 556, 380, 48}, {255, 220, 120, pulse}, mStartButton.isPressed ? 215 : 150);
        text.draw(gRenderer, "Enter : ぼうけんを はじめる", center, 571, {255, 246, 214, 255}, 14, true, TextCache::CENTER, pulse);
        text.draw(gRenderer, "[F3]画面スタイル  [F11]全画面  [F12]撮影  [Esc]おわる", center, 630, {196, 210, 235, 255}, 14, false, TextCache::CENTER, 190);
        return;
    }

    // 1. フルスクリーン背景イラスト
    if (mBgTexture.getTexture())
    {
        SDL_Rect bgRect = {0, 0, SCREEN_WIDTH, SCREEN_HEIGHT};
        SDL_RenderCopy(gRenderer, mBgTexture.getTexture(), nullptr, &bgRect);
    }

    // 2. 浮遊する光の粒子（時の歯車イメージの幻想ダスト）
    SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_ADD);
    for (int i = 0; i < 24; ++i)
    {
        const double speed = 0.018 + (i % 5) * 0.006;
        const int px = static_cast<int>((i * 73 + ticks * (0.01 + (i % 3) * 0.005))) % SCREEN_WIDTH;
        const int py = SCREEN_HEIGHT - (static_cast<int>(i * 59 + ticks * speed) % (SCREEN_HEIGHT + 40));
        const double pulse = 0.45 + 0.55 * std::sin(ticks * 0.003 + i * 1.1);
        const Uint8 a = static_cast<Uint8>(145.0 * pulse);
        const int sz = (i % 3 == 0) ? 5 : 3;
        if (i % 2 == 0)
        {
            SDL_SetRenderDrawColor(gRenderer, 255, 230, 115, a);
        }
        else
        {
            SDL_SetRenderDrawColor(gRenderer, 115, 245, 235, a);
        }
        SDL_Rect mote = {px, py, sz, sz};
        SDL_RenderFillRect(gRenderer, &mote);
    }

    // 3. タイトルロゴ背面の半透明グラデーションプレート
    SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_BLEND);
    SDL_Rect titlePlate = {118, 224, SCREEN_WIDTH - 236, 170};
    SDL_SetRenderDrawColor(gRenderer, 14, 22, 38, 165);
    SDL_RenderFillRect(gRenderer, &titlePlate);
    SDL_SetRenderDrawColor(gRenderer, 255, 215, 100, 215);
    SDL_RenderDrawRect(gRenderer, &titlePlate);
    SDL_Rect innerPlate = {124, 230, SCREEN_WIDTH - 248, 158};
    SDL_SetRenderDrawColor(gRenderer, 120, 210, 245, 130);
    SDL_RenderDrawRect(gRenderer, &innerPlate);
    SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_NONE);

    // 4. 救助隊エンブレム（ゆっくり上下に揺れる）
    if (mEmblemTexture.getTexture())
    {
        const int bobY = static_cast<int>(std::sin(ticks * 0.0025) * 6.0);
        constexpr int EMBLEM_SIZE = 164;
        SDL_Rect embDst = {(SCREEN_WIDTH - EMBLEM_SIZE) / 2, 46 + bobY, EMBLEM_SIZE, EMBLEM_SIZE};
        SDL_RenderCopy(gRenderer, mEmblemTexture.getTexture(), nullptr, &embDst);
    }

    // 5. タイトル文字
    TTF_Font* mainFont = mTitleFont ? mTitleFont : gFontB;
    TTF_Font* subFont = mSubFont ? mSubFont : gFontN;
    renderCenteredOutlined(gRenderer, mainFont, "不思議のダンジョン", 244, {255, 235, 115, 255});
    renderCenteredOutlined(gRenderer, subFont, "— 時の救助隊 —", 322, {165, 242, 255, 255});

    // 装飾ライン
    SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(gRenderer, 255, 220, 110, 200);
    SDL_Rect divLine = {260, 310, SCREEN_WIDTH - 520, 2};
    SDL_RenderFillRect(gRenderer, &divLine);
    SDL_SetRenderDrawBlendMode(gRenderer, SDL_BLENDMODE_NONE);

    // 6. スタートボタン
    mStartButton.Draw();
}

void Start::PlayMusic()
{
}
