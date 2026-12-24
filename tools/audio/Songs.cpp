// ヨモシビの曲。旋律はどれもこのゲームのために書いたもの。
// 「灯のともる旋律」（レから上のラへ跳ね上がり、ゆっくり降りてくる形）を、題名・宿・聖域・勝利では明るく、
// 夜の底・ヨナカ・敗北では暗く形を変えて使い、物語を1本につなげている。
#include "Audio.h"
#include "Score.h"

using namespace synth;

namespace
{
using Track = Song::Track;

// 環境音 --------------------------------------------------------------

void crickets(Song& _s, float _gain)
{
    Track& t = _s.track({nullptr, 1.0f, 0.0f, 0.25f});
    for (float at = 1.0f; at < _s.length() - 1.0f; at += _s.rng().range(1.4f, 3.6f))
    {
        const float f = _s.rng().range(3900.0f, 4700.0f), pan = _s.rng().range(-0.9f, 0.9f), level = _s.rng().range(0.4f, 1.0f);
        for (int k = 0; k < 5; ++k) { _s.place(t, at + k * 0.062f, sweep(Shape::SINE, f, f * 1.01f, 0.04f, 0.010f, 2.0f), _gain * level, pan); }
    }
}

void birds(Song& _s, float _gain)
{
    Track& t = _s.track({nullptr, 1.0f, 0.0f, 0.5f});
    for (float at = 0.8f; at < _s.length() - 1.0f; at += _s.rng().range(1.6f, 5.0f))
    {
        const float f = _s.rng().range(2300.0f, 3600.0f), pan = _s.rng().range(-0.9f, 0.9f);
        const int count = 2 + static_cast<int>(_s.rng().uni() * 4.0f);
        for (int k = 0; k < count; ++k)
        {
            const float up = _s.rng().range(0.8f, 1.35f);
            _s.place(t, at + k * _s.rng().range(0.10f, 0.15f), sweep(Shape::SINE, f * up, f * up * _s.rng().range(0.75f, 1.3f), 0.085f, 0.012f, 2.2f, 0.03f, 38.0f), _gain * _s.rng().range(0.4f, 1.0f), pan);
        }
    }
}

void drips(Song& _s, float _every, float _gain)
{
    Track& t = _s.track({nullptr, 1.0f, 0.0f, 0.9f, 0.4f});
    for (float at = 0.5f; at < _s.length() - 0.5f; at += _s.rng().range(_every * 0.5f, _every * 1.5f))
    {
        const float f = _s.rng().range(700.0f, 1500.0f);
        _s.place(t, at, sweep(Shape::SINE, f, f * 1.9f, 0.055f, 0.002f, 4.0f), _gain * _s.rng().range(0.3f, 1.0f), _s.rng().range(-0.9f, 0.9f));
    }
}

void crackle(Song& _s, float _perSecond, float _gain)
{
    Track& t = _s.track({nullptr, 1.0f, 0.0f, 0.12f});
    for (float at = 0.0f; at < _s.length(); at += _s.rng().range(0.1f, 1.9f) / _perSecond)
    {
        _s.place(t, at, noise(_s.rng().range(1400.0f, 4200.0f), 900.0f, 1.4f, _s.rng().range(0.006f, 0.022f), 0.0005f, 5.0f, _s.rng()), _gain * _s.rng().range(0.15f, 1.0f), _s.rng().range(-0.5f, 0.5f));
    }
}

// 曲 ------------------------------------------------------------------

Stereo title(int& _problems)
{
    Song s("灯のともる夜", 76, 4, 20, 11);
    s.setRoom(3.2f, 0.32f, 1.25f);
    s.setAir(5.0f);
    s.chords("Dadd9 | Gadd9 | Bm7 | A7sus4 | D | Bm7 | G | A | D/F# | G | Em7 | A7sus4 | G | D/F# | Em7 | Bm7 | G | A | Dadd9 | A7sus4");
    Track& box = s.track({musicBox, 0.17f, 0.15f, 0.45f, 0.35f, 0.0f, 0.0f, 0.35f});
    Track& lead = s.track({flute, 0.36f, -0.05f, 0.42f, 0.10f});
    Track& string = s.track({koto, 0.22f, -0.35f, 0.35f, 0.25f});
    Track& warm = s.track({pad, 0.085f, 0.0f, 0.45f, 0.0f, 0.8f});
    Track& low = s.track({bass, 0.26f, 0.0f, 0.08f});
    Track& far = s.track({glass, 0.09f, 0.4f, 0.7f, 0.4f});
    Track& bow = s.track({strings, 0.075f, 0.1f, 0.5f, 0.0f, 0.6f});
    s.arpeggio(box, 0, 20, "02435423", 0.5f, 69, 0.75f);
    s.melody(string, 2, "o4 d4. a8 b4 a4 | f+4 e2.", 0.8f);
    s.melody(lead, 4, "o5 d4. a8 b4 a4 | f+4 e8 d8 <b2> | d4. a8 >d4< b4 | a2. r4 |"
        "a4. b8 >d4< a4 | b4 a8 g8 d2 | g4. a8 b4 g4 | a4. e8 e2 |"
        "b4. a8 b4 >d4< | a4. f+8 d2 | g4. f+8 g4 b4 | f+4. e8 d4 <b4> |"
        "d4 g4 b4. a8 | a4 >c+4 e4. c+8 | d2.< a4 | e1", 0.8f);
    s.melody(string, 12, "o4 d8 g8 b8 >d8< b2 | f+8 a8 >d8 f+8 d2 | <e8 g8 b8 >e8< b2 | b8 >d8 f+8 a8 f+2 | <g8 b8 >d8 g8 d2 | <a8 >c+8 e8 a8 e2 | d8 a8 >d8 e8 f+2 | r1", 0.55f);
    s.sustain(warm, 0, 20, 55, 0.7f);
    s.sustain(bow, 12, 8, 62, 0.7f, 3);
    s.bassline(low, 2, 18, "R-----5-R---5---", 0.25f, 33, 0.8f);
    s.melody(far, 0, "o6 r2 a2 | r2. d4 | r1 | r2 e2 | r1 | r1 | r1 | r2 a4 >c+4 | r1 | r1 | r1 | <r2 a4 >e4 | r1 | r1 | r1 | r1 | r1 | r1 | <r4 a4 >d2 | r2 <a2", 0.7f);
    crickets(s, 0.011f);
    _problems += s.problems();
    return s.render(-19.0f);
}

Stereo inn(int& _problems)
{
    Song s("灯守の宿", 112, 3, 32, 12);
    s.setRoom(1.5f, 0.45f, 0.85f);
    s.setSwing(0.56f);
    s.chords("G | D/F# | Em7 | Bm7 | C | G/B | Am7 | D7 | G | D/F# | Em7 | Bm7 | C | D7 | G | G |"
        "C | D | Bm7 | Em7 | Am7 | D7 | Gmaj7 | G7 | C | D/C | Bm7 | E7 | Am7 | D7 | G | D7sus4");
    Track& lead = s.track({koto, 0.34f, -0.15f, 0.25f, 0.10f});
    Track& air = s.track({flute, 0.24f, 0.2f, 0.32f});
    Track& wood = s.track({marimba, 0.20f, 0.35f, 0.22f});
    Track& low = s.track({pizzicato, 0.42f, 0.0f, 0.15f});
    Track& warm = s.track({pad, 0.055f, 0.0f, 0.35f, 0.0f, 0.8f});
    Track& shake = s.track({shaker, 0.035f, 0.45f, 0.1f});
    Track& block = s.track({rim, 0.06f, -0.45f, 0.2f});
    const char* a1 = "o4 g4 >d4. e8 | d4< b4 a4 | b4. a8 g4 | f+4 d2 | e4 g4. a8 | b4 g4 d4 | e4 a4 >c4< | b4 a2 |";
    const char* a2 = "o4 g4 >d4. e8 | d4< b4 a4 | b4. >c8 d4 | <b2 a8 b8 | >c4< b4 a4 | a4. b8 f+4 | g2. | r4 >d8 e8 g8 a8";
    const char* b1 = "o5 c4. d8 e4 | f+4 e4 d4 | d4 <b4. >d8 | e2 d8 e8 | c4. <b8 a4 | a4 b4 >c4 | <b4. >d8 g4 | f2. |";
    const char* b2 = "o5 e4. d8 c4 | d4 e4 f+4 | d4. <b8 >d4 | <b4 >e4 d4 | c4 <b4 a4 | f+4 a4 >c4< | b4 g2 | a4 r2";
    s.melody(lead, 0, a1, 0.85f);
    s.melody(lead, 8, a2, 0.85f);
    s.melody(lead, 16, b1, 0.62f);
    s.melody(lead, 24, b2, 0.85f);
    s.melody(air, 16, b1, 0.8f);
    s.melody(air, 24, b2, 0.62f);
    s.melody(air, 8, "o5 r2. | r2. | r2. | r2. | e2 c4 | d4. e8 c4 | <b2.> | r2.", 0.6f);
    s.arpeggio(wood, 0, 32, "-1-3-2", 0.5f, 62, 0.62f, 0.8f);
    s.bassline(low, 0, 32, "R-5-3-R-5-8-", 0.5f, 38, 0.75f);
    s.sustain(warm, 0, 32, 55, 0.7f);
    s.beat(shake, 4, 28, "x-oxo-", 0.5f, 60, 0.8f);
    s.beat(block, 8, 24, "--o-x-", 0.5f, 84, 0.7f);
    crackle(s, 5.0f, 0.030f); // 囲炉裏の火
    _problems += s.problems();
    return s.render(-19.5f);
}

Stereo depart(int& _problems)
{
    Song s("出立", 96, 4, 16, 13);
    s.setRoom(2.0f, 0.4f, 1.1f);
    s.setAir(4.0f);
    s.chords("Em | Em/D | C | D | Em | G | C | D | Am7 | Bm7 | C | D | Em | C | Am7 | B7sus4 B7");
    Track& lead = s.track({koto, 0.32f, -0.12f, 0.3f, 0.18f});
    Track& air = s.track({flute, 0.24f, 0.15f, 0.35f});
    Track& low = s.track({strings, 0.12f, -0.1f, 0.22f, 0.0f, 0.35f, 2600.0f});
    Track& deep = s.track({bass, 0.25f});
    Track& drum = s.track({taiko, 0.42f, 0.0f, 0.3f});
    Track& skin = s.track({shime, 0.085f, 0.35f, 0.2f});
    Track& warm = s.track({pad, 0.07f, 0.0f, 0.4f, 0.0f, 0.7f});
    s.arpeggio(low, 0, 16, "00-00-01", 0.5f, 47, 0.8f, 0.55f);
    s.bassline(deep, 0, 16, "R--R--5-", 0.5f, 31, 0.8f);
    s.beat(drum, 0, 16, "X-----x-X--x--x-", 0.25f, 38, 0.95f);
    s.beat(skin, 4, 12, "o-xoo-x-o-xoo-xx", 0.25f, 64, 0.9f);
    s.sustain(warm, 0, 16, 55, 0.7f);
    s.melody(lead, 0, "o4 e4. b8 >c4< b4 | g4 f+8 e8 d2 | e4. b8 >e4 d4< | a2. r4 |"
        "o5 e4. d8< b4 g4 | b4. a8 g4 d4 | e4 g4 a4 b4 | a2 f+2 |"
        "o5 c4. <b8 a4 >c4 | <b4. a8 f+4 b4 | >e4. d8 c4 e4 | d4. e8 f+2 |"
        "o5 g4. f+8 e4 d4 | e2 c4< g4 | a4 >c4 e4 c4 | <b2 >d+2", 0.85f);
    s.melody(air, 8, "o5 c2 <a4 >c4 | <b2. b4 | >e2 c4 e4 | d2 f+2 | g2 e4 d4 | e2 c2 | a4 g4 e4 c4 | <b2 >f+2", 0.7f);
    _problems += s.problems();
    return s.render(-18.5f);
}

Stereo forest(int& _problems)
{
    Song s("木もれ日の森", 108, 4, 24, 14);
    s.setRoom(1.9f, 0.4f, 1.0f);
    s.chords("Fmaj7 | G/F | Em7 | Am7 | Dm7 | G | Cmaj7 | C | Fmaj7 | Em7 | Dm7 | Cmaj7 | Bb | F/A | Gsus4 | G |"
        "Fmaj7 | G/F | Em7 | Am7 | Dm7 | G | Cadd9 | Cadd9");
    Track& lead = s.track({flute, 0.33f, -0.08f, 0.3f, 0.10f});
    Track& strum = s.track({harp, 0.23f, 0.2f, 0.32f, 0.12f, 0.0f, 0.0f, 0.5f});
    Track& wood = s.track({marimba, 0.23f, -0.35f, 0.25f});
    Track& low = s.track({pizzicato, 0.42f, 0.0f, 0.15f});
    Track& warm = s.track({pad, 0.06f, 0.0f, 0.4f, 0.0f, 0.8f});
    Track& shake = s.track({shaker, 0.036f, 0.4f, 0.12f});
    Track& block = s.track({rim, 0.05f, -0.5f, 0.25f});
    Track& blip = s.track({pulseThin, 0.035f, 0.5f, 0.35f, 0.4f});
    s.arpeggio(strum, 0, 24, "02454231", 0.5f, 60, 0.7f, 1.6f);
    s.melody(lead, 0, "o5 c8 e8 a4. g8 e4 | d8 g8 b4. a8 g4 | b4 g8 e8 r8 d8 e4 | c2 r8 e8 g8 a8 | a4. f8 d4 f4 | g4. d8 <b4> d4 | e4 g8 b8 a4 g4 | e2 r2 |", 0.8f);
    s.melody(wood, 8, "o5 a4 a8 b8 >c4< a4 | g4 g8 a8 b4 g4 | f4 f8 g8 a4 f4 | e4. d8 c4 r4 | d4 f4 b-4 a8 f8 | c4 f4 a4 g8 f8 | g4. a8 g4 d4 | b2 r8 g8 a8 b8", 0.8f);
    s.melody(lead, 12, "o5 d4 f4 b-4 a8 f8 | c4 f4 a4 g8 f8 | g4. a8 g4 d4 | b2 r8 g8 a8 b8 |"
        "o6 c4. <a8 e4 a4 | b4. g8 d4 g4 | g4 e8 d8 e4 b4 | a2 r8 c8 e8 a8 | a4 f8 d8 f4 a4 | b4 g8 d8 g4 b4 | >c2.< g4 | e4 d4 c2", 0.8f);
    s.arpeggio(blip, 16, 8, "4-5-6-5-4-2-3-1-", 0.25f, 72, 0.8f, 0.7f);
    s.bassline(low, 0, 24, "R--5-R5-", 0.5f, 36, 0.75f);
    s.sustain(warm, 0, 24, 57, 0.7f);
    s.beat(shake, 2, 22, "o-x-ooxo", 0.25f, 60, 0.85f);
    s.beat(block, 8, 16, "--x---x---x--x--", 0.25f, 88, 0.7f);
    birds(s, 0.018f);
    _problems += s.problems();
    return s.render(-19.0f);
}

Stereo ruins(int& _problems)
{
    Song s("月影の遺跡", 76, 4, 20, 15);
    s.setRoom(3.8f, 0.38f, 1.5f);
    s.setEcho(0.75f, 0.42f);
    s.chords("A5 | A5 | Bbmaj7 | A5 | Dm | Bbmaj7 | Dm | A5 | A5 | Bbmaj7 | Dm | A5 | Dm | Dm | Bb | Bb | Dm | Bbmaj7 | Asus4 | A5");
    Track& string = s.track({koto, 0.34f, -0.15f, 0.4f, 0.32f});
    Track& wind = s.track({flute, 0.32f, 0.12f, 0.55f, 0.15f});
    Track& drone = s.track({pad, 0.09f, 0.0f, 0.4f, 0.0f, 0.8f, 1500.0f});
    Track& low = s.track({bass, 0.20f, 0.0f, 0.1f});
    Track& drum = s.track({taiko, 0.34f, 0.0f, 0.55f});
    Track& drop = s.track({harp, 0.13f, 0.4f, 0.45f, 0.4f, 0.0f, 0.0f, 0.4f});
    Track& stone = s.track({rim, 0.05f, -0.6f, 0.7f, 0.3f});
    s.sustain(drone, 0, 20, 45, 0.8f);
    s.bassline(low, 0, 20, "R-------", 0.5f, 33, 0.7f);
    s.melody(string, 0, "o4 a2. >e4 | f4 e2. | d4. <b-8 a4 f4 | e1 | f4. a8 >d4< a4 | b-4. a8 f4 d4 | d4 e4 f4 a4 | e2. r4 |", 0.85f);
    s.melody(string, 8, "o4 a8 r8 r4 e4 r4 | d4 r4 r2 | f8 r8 a8 r8 r2 | e4 r4 a8 r8 >e4 | <r1 | r4 a8 >d8 f4 r4 | r1 | r4 <f8 b-8 >d4 r4 |"
        "o5 d4< a4 f4 e4 | b-4 a4 f4 d4 | e4. f8 e4 d4 | <a1", 0.75f);
    s.melody(wind, 8, "o5 e2. f8 e8 | d4. <b-8 a2 | >d4. e8 f4 a4 | e1 | a2 f4 e4 | d2. e8 f8 | f4. e8 d4 <b-4 | >d1", 0.8f);
    s.arpeggio(drop, 4, 16, "4---5---3---2---", 0.5f, 62, 0.6f, 2.0f);
    s.beat(drum, 1, 19, "X---------------o-------x-------", 0.25f, 33, 0.8f);
    s.beat(stone, 0, 20, "--------x-----o---------o-------", 0.25f, 79, 0.7f);
    Track& air = s.track({nullptr, 1.0f, 0.0f, 0.2f});
    s.wind(air, 260.0f, 700.0f, 1.6f, 3.0f, 0.020f);
    _problems += s.problems();
    return s.render(-20.0f);
}

Stereo mist(int& _problems)
{
    Song s("霧灯りの湿原", 84, 3, 28, 16);
    s.setRoom(4.2f, 0.42f, 1.5f);
    s.setAir(4.0f);
    s.setEcho(1.0f, 0.45f);
    s.chords("Em9 | Em9 | Cmaj7 | Cmaj7 | Am9 | Am9 | F#m7b5 | B7sus4 | Gmaj7 | Gmaj7 | F#m7 | F#m7 | Cmaj7 | Cmaj7 | Bm7 | Bm7 |"
        "Em9 | Em9 | Cmaj7 | Cmaj7 | Am9 | Am9 | F#m7b5 | B7sus4 | Am9 | Bm7 | Em9 | Em9");
    Track& far = s.track({glass, 0.19f, 0.15f, 0.6f, 0.3f});
    Track& air = s.track({flute, 0.26f, -0.15f, 0.55f, 0.15f});
    Track& ripple = s.track({harp, 0.17f, 0.3f, 0.45f, 0.25f, 0.0f, 0.0f, 0.5f});
    Track& warm = s.track({pad, 0.12f, 0.0f, 0.5f, 0.0f, 0.9f});
    Track& low = s.track({bass, 0.22f, 0.0f, 0.1f});
    Track& deep = s.track({frameDrum, 0.17f, 0.0f, 0.5f});
    const char* a = "o5 b2. | g4 f+4 e4 | g2. | e4 <b4 g4> | c4. <b8 a4> | e2. | c2 <a4> | <b2. |";
    s.melody(far, 0, a, 0.8f);
    s.melody(air, 8, "o5 d2 b4 | a2 g4 | a2 c+4 | f+2. | g4. f+8 e4 | b2 g4 | f+2 d4 | <b2. |", 0.8f);
    s.melody(far, 16, a, 0.75f);
    s.melody(air, 16, "o5 r2. | r4 b4 a4 | g2. | r4 e4 g4 | a2 g4 | e2. | r4 e4 c4 | <b2. | >c4 e4 b4 | a2 f+4 | g4 f+4 <b4 | >e2.", 0.7f);
    s.arpeggio(ripple, 0, 28, "024542", 0.5f, 59, 0.65f, 2.0f);
    s.sustain(warm, 0, 28, 52, 0.75f);
    s.bassline(low, 0, 28, "R---5-", 0.5f, 31, 0.7f);
    s.beat(deep, 4, 24, "x-----o---o-", 0.5f, 43, 0.7f);
    drips(s, 0.9f, 0.085f);
    _problems += s.problems();
    return s.render(-20.0f);
}

Stereo volcano(int& _problems)
{
    Song s("炎の炉心", 138, 4, 32, 17);
    s.setAir(3.0f);
    s.setRoom(1.6f, 0.45f, 1.1f);
    s.chords("Dm | Dm | Eb | Dm | Dm | Dm | Eb | Cm | Dm | Dm | Eb | Dm | Dm | Dm | Eb | Cm | Gm | Gm | Dm | Dm | Eb | Eb | Dm | A |"
        "Dm | Dm | Eb | Dm | Dm | Dm | Eb | Dm");
    Track& riff = s.track({lute, 0.26f, -0.3f, 0.18f, 0.05f});
    Track& horn = s.track({brass, 0.20f, 0.05f, 0.3f, 0.0f, 0.3f});
    Track& bow = s.track({strings, 0.10f, 0.25f, 0.25f, 0.0f, 0.4f});
    Track& low = s.track({chipBass, 0.20f, 0.0f, 0.03f});
    Track& deep = s.track({bass, 0.22f});
    Track& drum = s.track({taiko, 0.42f, 0.0f, 0.22f});
    Track& skin = s.track({shime, 0.10f, 0.3f, 0.15f});
    Track& iron = s.track({anvil, 0.05f, -0.45f, 0.35f});
    Track& dark = s.track({choir, 0.06f, 0.0f, 0.4f, 0.0f, 0.6f});
    const char* riffs = "o3 d8 d8 >d8< d8 e-8 d8 c8 d8 | d8 d8 f8 d8 g8 f8 e-8 d8 | e-8 e-8 >e-8< e-8 g8 e-8 d8 e-8 | d8 d8 >d8 c8< a8 f8 e-8 d8 |"
        "d8 d8 >d8< d8 e-8 d8 c8 d8 | d8 d8 f8 d8 g8 f8 e-8 d8 | e-8 e-8 >e-8< e-8 b-8 g8 e-8 d8 | c8 c8 >c8< c8 g8 e-8 d8 c8 |";
    s.melody(riff, 0, riffs, 0.85f);
    s.melody(riff, 8, riffs, 0.7f);
    s.melody(riff, 24, "o3 d8 d8 >d8< d8 e-8 d8 c8 d8 | d8 d8 f8 d8 g8 f8 e-8 d8 | e-8 e-8 >e-8< e-8 g8 e-8 d8 e-8 | d8 d8 >d8 c8< a8 f8 e-8 d8 |"
        "d8 d8 >d8< d8 e-8 d8 c8 d8 | d8 d8 f8 d8 g8 f8 e-8 d8 | e-8 e-8 >e-8< e-8 b-8 g8 e-8 d8 | d4 r4 r8 d8 f8 a8", 0.7f);
    s.melody(horn, 8, "o4 d4. a8 a4 g8 f8 | a2. r4 | b-4. a8 g4 e-4 | f4 e-4 d2 | d4. a8 >d4 c8 <b-8 | a2. g8 f8 | g4. f8 e-4 g4 | c2 e-4 g4 |", 0.85f);
    s.melody(bow, 16, "o5 d4. c8 <b-4 g4 | a4 b-4 >d2 | <a4. g8 f4 a4 | d2. r4 | e-4 g4 b-4 >e-4 | d4 c4 <b-4 g4 | a2. f4 | e2 a2 |", 0.85f);
    s.melody(horn, 24, "o5 d4. <a8 a4 g8 f8 | a2. >c4< | b-4. >c8< b-4 g4 | a4 g8 f8 d2 | d4. a8 >d4 e-4 | f4 e-8 d8 c4 <a4 | b-4 a4 g4 e-4 | d1", 0.95f);
    s.sustain(dark, 16, 16, 50, 0.8f);
    s.bassline(low, 0, 32, "RR8RRR5R", 0.5f, 38, 0.8f);
    s.bassline(deep, 0, 32, "R-------", 0.5f, 31, 0.7f);
    s.beat(drum, 0, 16, "X--x--X-x-X-x-x-", 0.25f, 40, 0.95f);
    s.beat(drum, 16, 8, "X-------X-x-----", 0.25f, 38, 0.95f);
    s.beat(drum, 24, 8, "X--x--X-x-X-x-xx", 0.25f, 40, 1.0f);
    s.beat(skin, 4, 12, "o-o-X-ooo-o-X-ox", 0.25f, 66, 0.9f);
    s.beat(skin, 24, 8, "ooooX-ooooooX-xx", 0.25f, 66, 0.95f);
    s.beat(iron, 8, 24, "----------------X---------------", 0.25f, 74, 0.8f);
    Track& heat = s.track({nullptr, 1.0f, 0.0f, 0.1f});
    s.wind(heat, 60.0f, 150.0f, 0.9f, 5.0f, 0.11f);
    crackle(s, 7.0f, 0.03f);
    _problems += s.problems();
    return s.render(-17.5f);
}

Stereo ice(int& _problems)
{
    Song s("氷晶の回廊", 92, 4, 20, 18);
    s.setRoom(4.0f, 0.18f, 1.4f);
    s.setAir(7.0f);
    s.setEcho(0.75f, 0.42f);
    s.chords("Bm9 | Gmaj7 | Dmaj7 | A | Bm9 | Gmaj7 | Em9 | F#sus4 | Gmaj7 | A | F#m7 | Bm7 | Gmaj7 | A | D | D | Em9 | F#m7 | Gmaj7 | F#sus4");
    Track& shine = s.track({glass, 0.085f, 0.0f, 0.45f, 0.15f, 0.0f, 0.0f, 0.8f});
    Track& lead = s.track({musicBox, 0.24f, 0.0f, 0.5f, 0.3f});
    Track& air = s.track({flute, 0.20f, 0.15f, 0.55f, 0.1f});
    Track& warm = s.track({pad, 0.10f, 0.0f, 0.5f, 0.0f, 0.9f});
    Track& low = s.track({bass, 0.22f, 0.0f, 0.08f});
    Track& jingle = s.track({shaker, 0.026f, 0.35f, 0.3f});
    Track& deep = s.track({frameDrum, 0.18f, 0.0f, 0.35f});
    Track& voices = s.track({choir, 0.055f, 0.0f, 0.6f, 0.0f, 0.7f});
    s.arpeggio(shine, 0, 20, "0243542102435465", 0.25f, 73, 0.75f, 1.5f);
    s.melody(lead, 0, "o5 f+2 >d4 c+4< | b2. a4 | a4. f+8 d2 | e2. r4 | f+2 >d4 e4 | f+2< b4 >d4 | d4 c+4< b4 g4 | f+2 b2 |"
        "b4. >c+8 d4< b4 | >c+4. <a8 e2 | a4. b8 >c+4< a4 | b2. r4 | b4 >d4 g4 f+4 | e2 c+4< a4 | >d1< | r2 a4 f+4 |"
        "g4. f+8 e4 g4 | a4. f+8 e4 c+4 | d4 f+4 b2 | f+1", 0.8f);
    s.melody(air, 8, "o5 d2. g4 | e2. c+4 | c+2 e4 c+4 | d2. r4 | g2 b4 a4 | a2 e4 c+4 | f+2. e4 | d1 | <b2 >e2 | c+2 e2 | d2. b4 | <b1", 0.7f);
    s.sustain(warm, 0, 20, 54, 0.75f);
    s.sustain(voices, 12, 8, 59, 0.7f, 3);
    s.bassline(low, 0, 20, "R-----5-", 0.5f, 31, 0.75f);
    s.beat(jingle, 4, 16, "x-o-", 0.5f, 60, 0.9f);
    s.beat(deep, 8, 12, "x-----o-", 0.5f, 41, 0.75f);
    Track& gale = s.track({nullptr, 1.0f, 0.0f, 0.2f});
    s.wind(gale, 500.0f, 1700.0f, 3.5f, 4.0f, 0.022f);
    _problems += s.problems();
    return s.render(-19.5f);
}

Stereo sanctum(int& _problems)
{
    Song s("星の聖域", 63, 4, 16, 19);
    s.setRoom(4.8f, 0.25f, 1.6f);
    s.setEcho(0.5f, 0.4f);
    s.chords("D | A/C# | Bm7 | G | D/F# | Em7 | Gmaj7 | A7sus4 | Bm7 | F#m7 | G | D/F# | Em7 | D/F# | G | A7sus4");
    constexpr int UP = 1; // ニ長調で書き、半音上げて鳴らす
    Track& lead = s.track({flute, 0.27f, 0.0f, 0.55f, 0.12f, 0.0f, 0.0f, 0.0f, UP});
    Track& voices = s.track({choir, 0.16f, 0.0f, 0.55f, 0.0f, 0.8f, 0.0f, 0.0f, UP});
    Track& strum = s.track({harp, 0.20f, 0.1f, 0.45f, 0.2f, 0.0f, 0.0f, 0.6f, UP});
    Track& star = s.track({glass, 0.09f, 0.3f, 0.7f, 0.5f, 0.0f, 0.0f, 0.3f, UP});
    Track& bow = s.track({strings, 0.09f, -0.1f, 0.5f, 0.0f, 0.7f, 0.0f, 0.0f, UP});
    Track& low = s.track({bass, 0.22f, 0.0f, 0.1f, 0.0f, 0.0f, 0.0f, 0.0f, UP});
    Track& toll = s.track({bell, 0.07f, -0.4f, 0.7f, 0.0f, 0.0f, 0.0f, 0.0f, UP});
    s.sustain(voices, 0, 16, 57, 0.75f);
    s.sustain(bow, 8, 8, 50, 0.75f);
    s.arpeggio(strum, 0, 16, "0123456765432123", 0.25f, 50, 0.65f, 3.0f);
    s.melody(lead, 0, "o5 d4. a8 b4 a4 | e2 c+4 e4 | f+4. e8 d4 <b4> | d2. r4 | a4. b8 >d4< a4 | b4 a8 g8 e2 | f+4 g4 b4 >d4< | a2. r4 |"
        "o6 d4. c+8< b4 f+4 | a4. f+8 e4 c+4 | d4 g4 b4 >d4< | a2. f+4 | g4. f+8 e4 g4 | f+4 a4 >d4 f+4 | e4 d4< b4 g4 | e2 a2", 0.8f);
    s.arpeggio(star, 0, 16, "4-------6---5-------7-----------", 0.25f, 74, 0.8f, 2.0f);
    s.bassline(low, 0, 16, "R---5---", 0.5f, 31, 0.7f);
    s.melody(toll, 0, "o4 d1 | r1 | r1 | r1 | d1 | r1 | r1 | r1 | <b1 | r1 | r1 | r1 | >e1 | r1 | r1 | r1", 0.8f);
    _problems += s.problems();
    return s.render(-19.5f);
}

Stereo desert(int& _problems)
{
    Song s("砂に眠る都", 104, 4, 24, 20);
    s.setAir(3.0f);
    s.setRoom(1.8f, 0.45f, 1.1f);
    s.chords("E | F | E | E | E | F | Dm | E | Am | Am | E | E | F | Dm | E | E | E | F | E | E | E | F | Dm | E");
    Track& string = s.track({lute, 0.36f, -0.2f, 0.22f, 0.15f});
    Track& reed = s.track({flute, 0.33f, 0.15f, 0.38f, 0.15f});
    Track& drone = s.track({pad, 0.08f, 0.0f, 0.35f, 0.0f, 0.7f, 1300.0f});
    Track& low = s.track({bass, 0.25f, 0.0f, 0.06f});
    Track& dum = s.track({frameDrum, 0.42f, -0.05f, 0.2f});
    Track& tek = s.track({shime, 0.11f, 0.25f, 0.2f});
    Track& jingle = s.track({shaker, 0.040f, 0.45f, 0.12f});
    Track& strum = s.track({harp, 0.13f, 0.4f, 0.3f, 0.2f});
    const char* a = "o4 e8 f8 g+4 a8 g+8 f8 e8 | f4. a8 >c4< a4 | b4 a8 g+8 f8 g+8 e4 | e2 r2 | b8 >c8< b8 a8 g+4 b4 | a4 >c8< b8 a4 f4 | >d4 c8< b8 a4 f4 |";
    s.melody(string, 0, std::string(a) + "g+4 f8 g+8 e2 |", 0.85f);
    s.melody(reed, 8, "o5 e2. d8 c8 | <b8 >c8 d8 c8 <a2 | b4. a8 g+4 b4 | e2. r4 | >c4. <b8 a4 f4 | d4 f4 a4 >d4 | <b4. >c8 <b8 a8 g+8 f8 | e1 |", 0.82f);
    s.arpeggio(strum, 8, 8, "0-23-23-", 0.5f, 57, 0.7f, 1.0f);
    s.melody(string, 16, std::string(a) + "g+4 f8 g+8 e2", 0.8f);
    s.melody(reed, 16, "o5 r1 | r2 c4 <a4 | b2. r4 | r4 g+8 a8 b8 >c8 d4 | <b2 g+2 | a2 >c4 <a4 | >d2 c4 <a4 | g+2 e2", 0.7f);
    s.sustain(drone, 0, 24, 52, 0.75f, 2);
    s.bassline(low, 0, 24, "R--R--5-", 0.5f, 31, 0.8f);
    s.beat(dum, 0, 24, "X-----x-X-------", 0.25f, 45, 0.9f);
    s.beat(tek, 0, 24, "--x-x-----oox-o-", 0.25f, 68, 0.9f);
    s.beat(jingle, 4, 20, "x-oox-oo", 0.25f, 60, 0.8f);
    Track& sand = s.track({nullptr, 1.0f, 0.0f, 0.1f});
    s.wind(sand, 700.0f, 2600.0f, 1.2f, 4.0f, 0.018f);
    _problems += s.problems();
    return s.render(-18.8f);
}

Stereo fungal(int& _problems)
{
    Song s("胞子の谷", 120, 4, 28, 21);
    s.setRoom(1.5f, 0.45f, 0.9f);
    s.setSwing(0.60f);
    s.chords("Gm7 | C7 | Gm7 | C7 | Ebmaj7 | D7 | Gm7 | D7 | Cm7 | F7 | Bbmaj7 | Ebmaj7 | Am7b5 | D7 | Gm7 | G7 | Cm7 | D7 | Gm7 | D7 |"
        "Gm7 | C7 | Gm7 | C7 | Ebmaj7 | D7 | Gm7 | D7");
    Track& wood = s.track({marimba, 0.36f, -0.15f, 0.2f, 0.08f});
    Track& blip = s.track({pulse, 0.085f, 0.2f, 0.28f, 0.2f});
    Track& low = s.track({pizzicato, 0.48f, 0.0f, 0.12f});
    Track& chords = s.track({harp, 0.15f, 0.35f, 0.22f});
    Track& warm = s.track({pad, 0.045f, 0.0f, 0.4f, 0.0f, 0.8f});
    Track& shake = s.track({shaker, 0.036f, 0.45f, 0.1f});
    Track& pop = s.track({rim, 0.07f, -0.4f, 0.25f, 0.15f});
    Track& deep = s.track({frameDrum, 0.22f, 0.0f, 0.12f});
    const char* a = "o5 d8 r8 <b-8 >d8 r8 c8 <b-8 g8 | a8 r8 g8 a8 r8 b-8 g4 | >d8 r8 <b-8 >d8 r8 f8 d8 <b-8 | >c8 <a8 g8 e8 g2 |"
        "b-8 r8 g8 b-8 r8 >d8 <b-4 | a8 r8 f+8 a8 r8 >c8 <a4 | g8 a8 b-8 >c8 d4 <b-4 | a4 f+4 d2";
    s.melody(wood, 0, a, 0.85f);
    s.melody(blip, 8, "o5 e-4. d8 c4 <g4 | a4. >c8 <f4 a4 | >d4. c8 <b-4 f4 | g4 b-4 >e-4 d4 | c4. <b-8 a4 e-4 | f+4 a4 >c4 <a4 | b-4. a8 g4 d4 | f4 g4 b4 >d4", 0.85f);
    s.melody(wood, 16, "o5 e-8 d8 c8 <g8 b-4 g4 | >d8 c8 <a8 f+8 a4 f+4 | g8 r8 b-8 r8 >d8 r8 <g8 r8 | f+8 a8 >c8 <a8 f+4 r4", 0.85f);
    s.melody(wood, 20, a, 0.85f);
    s.melody(blip, 20, "o5 r1 | r2 r8 e8 g8 b-8 | r1 | r2 e4 c4 | r1 | r2 r8 f+8 a8 >c8 | <r1 | r8 d8 f+8 a8 >d4 r4", 0.7f);
    s.arpeggio(chords, 0, 28, "--1---1-", 0.5f, 58, 0.7f, 0.6f);
    s.arpeggio(chords, 0, 28, "--2---2-", 0.5f, 58, 0.7f, 0.6f);
    s.bassline(low, 0, 28, "R-5-R-85", 0.5f, 34, 0.8f);
    s.sustain(warm, 0, 28, 55, 0.7f);
    s.beat(shake, 4, 24, "x-ox-oxo", 0.5f, 60, 0.8f);
    s.beat(pop, 0, 28, "--x--ox-", 0.5f, 80, 0.8f);
    s.beat(deep, 0, 28, "x---o--o", 0.5f, 47, 0.8f);
    drips(s, 1.4f, 0.06f);
    _problems += s.problems();
    return s.render(-19.0f);
}

Stereo clockwork(int& _problems)
{
    Song s("止まった大時計", 120, 4, 32, 22);
    s.setRoom(2.4f, 0.35f, 1.2f);
    s.chords("Cm | G/B | Ab | G | Cm | Fm | G7 | Cm | Eb | Bb/D | Cm | G/B | Ab | Eb/G | Fm7 | G7 | Cm | G/B | Ab | G | Cm | Fm | G7 | Cm |"
        "Fm7 | Bb7 | Ebmaj7 | Abmaj7 | Dm7b5 | G7 | Cm | G7");
    Track& box = s.track({musicBox, 0.27f, 0.05f, 0.35f, 0.18f});
    Track& bow = s.track({strings, 0.13f, -0.15f, 0.35f, 0.0f, 0.5f});
    Track& air = s.track({flute, 0.24f, 0.15f, 0.35f});
    Track& low = s.track({pizzicato, 0.44f, 0.0f, 0.18f});
    Track& gear = s.track({marimba, 0.13f, 0.4f, 0.2f});
    Track& warm = s.track({pad, 0.05f, 0.0f, 0.4f, 0.0f, 0.8f});
    Track& tock = s.track({tick, 0.09f, -0.35f, 0.3f});
    Track& tack = s.track({tick, 0.09f, 0.35f, 0.3f});
    Track& cog = s.track({rim, 0.035f, 0.55f, 0.25f, 0.2f});
    Track& toll = s.track({bell, 0.10f, 0.0f, 0.6f});
    const char* a = "o5 c8 e-8 g8 e-8 c8 <g8 >c4 | d8 e-8 f8 e-8 d8 <b8 >d4 | c8 e-8 a-8 g8 e-8 c8 e-4 | d4 <b4 g2 |"
        "o5 g4 e-8 g8 >c4< g4 | a-4 f8 a-8 >c4< a-4 | g8 f8 e-8 d8 <b8 >d8 f4 | e-4 c2 r4 |";
    s.melody(box, 0, a, 0.8f);
    s.melody(bow, 8, "o5 g4. b-8 g4 e-4 | f4. g8 f4 d4 | e-4. f8 e-4 c4 | d2. r4 | c4 e-4 a-4. g8 | g4. f8 e-4 <b-4 | >c4. d8 e-4 c4 | d4 f4 b4 g4 |", 0.85f);
    s.melody(box, 16, a, 0.8f);
    s.melody(air, 16, "o5 r1 | r1 | r2 c4 e-4 | d2 <b2 | >e-2. d8 c8 | c2 f4 e-4 | d2. g4 | e-4 c2 r4 |"
        "o5 a-4. g8 f4 a-4 | a-4 g4 f4 d4 | g4. f8 e-4 g4 | g4 f4 e-4 c4 | f4. e-8 d4 f4 | d4 <b4 g4 b4 | >c4 e-4 g4 >c4< | d4 <b4 g2", 0.8f);
    s.arpeggio(gear, 0, 32, "0-21-24-2-31-21-", 0.25f, 60, 0.7f, 0.8f);
    s.bassline(low, 0, 32, "R--R5---R--R3-5-", 0.25f, 34, 0.8f);
    s.sustain(warm, 0, 32, 55, 0.7f);
    s.beat(tock, 0, 32, "X-------X-------", 0.25f, 96, 0.9f);
    s.beat(tack, 0, 32, "----X-------X---", 0.25f, 91, 0.9f);
    s.beat(cog, 8, 24, "o-ooo-o-", 0.25f, 100, 0.8f);
    s.melody(toll, 0, "o3 g1 | r1 | r1 | r1 | r1 | r1 | r1 | r1 | g1 | r1 | r1 | r1 | r1 | r1 | r1 | r1 | g1 | r1 | r1 | r1 | r1 | r1 | r1 | r1 | c1 | r1 | r1 | r1 | r1 | g1 | r1 | r1", 0.85f);
    _problems += s.problems();
    return s.render(-19.0f);
}

Stereo abyss(int& _problems)
{
    Song s("夜の底", 58, 4, 16, 23);
    s.setRoom(5.2f, 0.45f, 1.7f);
    s.setEcho(1.0f, 0.5f);
    s.chords("Dm | Dm | Bbmaj7 | Bbmaj7 | Gm | Gm | Asus4 | A | Dm | Bbmaj7 | Gm | Dm/F | Eb | Eb | A7sus4 | A7");
    Track& voices = s.track({choir, 0.17f, 0.0f, 0.6f, 0.0f, 0.8f});
    Track& lead = s.track({strings, 0.17f, -0.05f, 0.5f, 0.1f, 0.4f, 3000.0f});
    Track& box = s.track({musicBox, 0.13f, 0.35f, 0.7f, 0.55f});
    Track& drone = s.track({pad, 0.13f, 0.0f, 0.4f, 0.0f, 0.9f, 900.0f});
    Track& low = s.track({bass, 0.26f, 0.0f, 0.1f});
    Track& heart = s.track({taiko, 0.30f, 0.0f, 0.4f});
    Track& toll = s.track({bell, 0.09f, -0.2f, 0.8f});
    s.sustain(voices, 0, 16, 50, 0.75f);
    s.sustain(drone, 0, 16, 41, 0.8f);
    s.bassline(low, 0, 16, "R-------", 0.5f, 31, 0.75f);
    s.beat(heart, 0, 16, "x-o-------------", 0.25f, 31, 0.9f);
    s.melody(lead, 0, "o4 d4. a8 b-4 a4 | f2 e4 d4 | d4. a8 >d4 <a4 | b-2. r4 | >d4. c8 <b-4 g4 | a4 b-4 g2 | e2 d4 e4 | c+2. r4 |"
        "a4. g8 f4 a4 | >d4. c8 <b-4 f4 | g4 b-4 >d4 g4 | f2 e4 d4 | e-2. <b-4 | g4 b-4 >e-2 | d4 e4 d2 | c+2. r4", 0.85f);
    s.melody(box, 0, "o5 r1 | r2 r8 a8 >d4 | r1 | r2 <b-8 a8 f4 | r1 | r2 r8 g8 b-4 | r1 | r4 e4 c+4 <a4 | r1 | r1 | >r2 d8 a8 b-4 | r1 | r4 b-4 g4 e-4 | r1 | r1 | r4 e8 a8 >c+2", 0.7f);
    s.melody(toll, 0, "o3 d1 | r1 | r1 | r1 | g1 | r1 | r1 | r1 | d1 | r1 | r1 | r1 | e-1 | r1 | r1 | r1", 0.8f);
    Track& gale = s.track({nullptr, 1.0f, 0.0f, 0.35f});
    s.wind(gale, 130.0f, 520.0f, 2.2f, 3.0f, 0.045f);
    _problems += s.problems();
    return s.render(-20.0f);
}

Stereo boss(int& _problems)
{
    Song s("主", 152, 4, 40, 24);
    s.setAir(5.0f);
    s.setRoom(1.5f, 0.45f, 1.1f);
    s.chords("Cm | Cm | Ab | Bb | Cm | Cm | Ab | G | Cm | Bb | Ab | Eb/G | Fm | Cm/Eb | Dm7b5 | G | Ab | Bb | Cm | Cm | Ab | Bb | G | G |"
        "Fm | Fm | Cm | Cm | Db | Db | G | G | Cm | Bb | Ab | Eb/G | Fm | Cm/Eb | Dm7b5 | G");
    Track& horn = s.track({brass, 0.21f, 0.05f, 0.28f, 0.0f, 0.3f});
    Track& bow = s.track({strings, 0.12f, -0.2f, 0.25f, 0.0f, 0.5f});
    Track& chug = s.track({strings, 0.14f, 0.2f, 0.12f, 0.0f, 0.3f, 3800.0f});
    Track& arp = s.track({pulseThin, 0.055f, -0.4f, 0.18f, 0.15f});
    Track& low = s.track({chipBass, 0.17f});
    Track& deep = s.track({bass, 0.26f});
    Track& drum = s.track({taiko, 0.42f, 0.0f, 0.2f});
    Track& back = s.track({snare, 0.16f, 0.05f, 0.2f});
    Track& high = s.track({hat, 0.045f, 0.4f, 0.05f});
    Track& crash = s.track({cymbal, 0.12f, -0.2f, 0.25f});
    Track& dark = s.track({choir, 0.12f, 0.0f, 0.45f, 0.0f, 0.7f});
    const char* theme = "o5 c4. <g8 >c4 e-4 | d4. <b-8 f4 b-4 | >c4. <a-8 >c4 e-4 | <g2 f4 e-4 | f4. g8 a-4 f4 | g4. f8 e-4 c4 | d4. e-8 f4 a-4 | g2 b4 >d4 |";
    s.arpeggio(chug, 0, 40, "00100120", 0.5f, 48, 0.85f, 0.5f);
    s.melody(horn, 0, "o4 c8 r8 r4 r8 c8 e-4 | c2 r2 | a-8 r8 r4 r8 a-8 g4 | f2 r4 d4 | c8 r8 r4 r8 c8 e-4 | g2 r2 | a-4 g4 e-4 c4 | d2 <b2 |", 0.85f);
    s.melody(horn, 8, theme, 0.9f);
    s.melody(bow, 16, "o5 e-2 c4 e-4 | f2 d4 f4 | g2. f8 e-8 | c2 r4 <g4 | >c4 e-4 a-4 g4 | f4. e-8 d4 f4 | g2 f4 d4 | <b2 >d2 |", 0.9f);
    s.melody(bow, 24, "o5 c2 a-2 | g4 f2. | e-2 g2 | c1 | f2 a-2 | a-4 f4 d-2 | d2 g2 | g2 b2 |", 0.85f);
    s.melody(horn, 32, "o5 c4. <g8 >c4 e-4 | d4. <b-8 f4 b-4 | >c4. <a-8 >c4 e-4 | <g2 f4 e-4 | f4. g8 a-4 f4 | g4. f8 e-4 c4 | d4. e-8 f4 a-4 | g2 b4 >d4", 0.95f);
    s.melody(bow, 32, "o5 g4. e-8 g4 >c4 | <b-4. f8 d4 f4 | a-4. e-8 a-4 >c4 | <b-2 a-4 g4 | a-4. b-8 >c4< a-4 | >c4. <b-8 g4 e-4 | f4. g8 a-4 >c4< | b2 >d4 g4", 0.75f);
    s.arpeggio(arp, 8, 16, "0243524302435243", 0.25f, 72, 0.8f, 0.6f);
    s.arpeggio(arp, 32, 8, "0243524302435243", 0.25f, 72, 0.85f, 0.6f);
    s.sustain(dark, 16, 16, 53, 0.85f);
    s.bassline(low, 0, 24, "RRR8RR5R", 0.5f, 36, 0.8f);
    s.bassline(low, 32, 8, "RRR8RR5R", 0.5f, 36, 0.85f);
    s.bassline(deep, 0, 40, "R---R---", 0.5f, 31, 0.7f);
    s.beat(drum, 0, 24, "X--x--X---x-X-x-", 0.25f, 40, 0.95f);
    s.beat(drum, 24, 6, "X-----x-----x---", 0.25f, 36, 0.95f);
    s.beat(drum, 30, 2, "X-x-X-x-XxXxXXXX", 0.25f, 41, 0.95f);
    s.beat(drum, 32, 8, "X--x--X---x-X-xx", 0.25f, 40, 1.0f);
    s.beat(back, 8, 16, "----X-------X--o", 0.25f, 55, 0.85f);
    s.beat(back, 32, 8, "----X--o----X-oo", 0.25f, 55, 0.9f);
    s.beat(high, 4, 20, "x-o-x-oo", 0.25f, 60, 0.8f);
    s.beat(high, 32, 8, "x-o-x-oo", 0.25f, 60, 0.85f);
    for (int bar : {0, 8, 16, 32}) { s.beat(crash, bar, 1, "X---------------", 0.25f, 60, 0.9f); }
    _problems += s.problems();
    return s.render(-17.0f);
}

Stereo yonaka(int& _problems)
{
    Song s("はじまりの影", 144, 4, 44, 25);
    s.setAir(4.0f);
    s.setRoom(2.2f, 0.4f, 1.3f);
    s.chords("Dm | Dm | Bb | A | Dm | C | Bb | F/A | Gm | Dm/F | Eb | A | Bb | C | Dm | F | Gm | A | Bb | A |"
        "D | Bm7 | G | A | D/F# | G | Em7 | A7sus4 | G | A | Bm7 | A | D/F# | G | A | A |"
        "Gm | Dm/F | Eb | Dm | Gm | Bb | Asus4 | A");
    Track& horn = s.track({brass, 0.20f, 0.05f, 0.3f, 0.0f, 0.3f});
    Track& bow = s.track({strings, 0.15f, -0.15f, 0.3f, 0.0f, 0.5f});
    Track& voices = s.track({choir, 0.15f, 0.0f, 0.5f, 0.0f, 0.8f});
    Track& chug = s.track({strings, 0.12f, 0.25f, 0.12f, 0.0f, 0.3f, 3800.0f});
    Track& box = s.track({musicBox, 0.15f, 0.3f, 0.45f, 0.3f});
    Track& air = s.track({flute, 0.26f, 0.0f, 0.4f});
    Track& arp = s.track({pulseThin, 0.05f, -0.4f, 0.2f, 0.2f});
    Track& low = s.track({chipBass, 0.15f});
    Track& deep = s.track({bass, 0.27f});
    Track& drum = s.track({taiko, 0.42f, 0.0f, 0.22f});
    Track& back = s.track({snare, 0.14f, 0.05f, 0.2f});
    Track& high = s.track({hat, 0.04f, 0.4f, 0.05f});
    Track& crash = s.track({cymbal, 0.12f, -0.2f, 0.3f});
    Track& toll = s.track({bell, 0.13f, 0.0f, 0.5f});
    // 夜: 灯のともる旋律を短調で
    s.melody(horn, 4, "o5 d4. a8 b-4 a4 | g4. e8 c2 | d4. b-8 >d4< b-4 | a2. f4 | b-4. a8 g4 b-4 | a4. f8 d4 f4 | g4 b-4 >e-4 d4 | c+2< a2 |", 0.9f);
    s.melody(bow, 12, "o6 d4. c8< b-4 f4 | >e4. d8 c4< g4 | >f4 e4 d4< a4 | >c4. <a8 f4 a4 | b-4 a4 g4 b-4 | a4 >c+4 e4 c+4 | d4 f4 d4< b-4 | a2 r2 |", 0.9f);
    // 夜明け: 同じ旋律が長調に変わる
    s.melody(air, 20, "o5 d4. a8 b4 a4 | f+4 e8 d8 <b2> | d4. a8 >d4< b4 | a2. r4 | a4. b8 >d4< a4 | b4 a8 g8 d2 | g4. a8 b4 g4 | a4. e8 e2 |", 0.9f);
    s.melody(bow, 20, "o5 d4. a8 b4 a4 | f+4 e8 d8 <b2> | d4. a8 >d4< b4 | a2. r4 | a4. b8 >d4< a4 | b4 a8 g8 d2 | g4. a8 b4 g4 | a4. e8 e2 |"
        "b4. a8 b4 >d4 | c+4. <a8 e4 a4 | >d4 c+4 <b4 f+4 | a2. >e4 | f+4. e8 d4 <a4 | b4. a8 g4 b4 | >c+4 e4 a4 e4 | c+1 |", 0.85f);
    s.melody(horn, 28, "o4 g2 b2 | a2 >c+2 | d2 <b2 | a2. >c+4 | d2 f+4 e4 | d2 <b4 >d4 | e2 c+2 | <a1 |", 0.75f);
    s.melody(horn, 36, "o5 d4. c8 <b-4 g4 | a4. g8 f4 d4 | g4. f8 e-4 g4 | f2 d2 | g4 a4 b-4 >d4 | f4 d4 <b-4 >d4 | e2 d4 e4 | c+1", 0.95f);
    s.melody(bow, 36, "o6 d4. c8 <b-4 g4 | a4. g8 f4 d4 | g4. f8 e-4 g4 | f2 d2 | g4 a4 b-4 >d4 | f4 d4 <b-4 >d4 | e2 d4 e4 | c+1", 0.8f);
    s.sustain(voices, 0, 44, 53, 0.85f);
    s.arpeggio(chug, 0, 20, "00100120", 0.5f, 50, 0.85f, 0.5f);
    s.arpeggio(chug, 28, 16, "00100120", 0.5f, 50, 0.85f, 0.5f);
    s.arpeggio(box, 20, 16, "02435423", 0.5f, 69, 0.8f);
    s.arpeggio(arp, 12, 8, "0243524302435243", 0.25f, 69, 0.8f, 0.6f);
    s.arpeggio(arp, 28, 16, "0243524302435243", 0.25f, 69, 0.8f, 0.6f);
    s.bassline(low, 4, 16, "RRR8RR5R", 0.5f, 36, 0.8f);
    s.bassline(low, 28, 16, "RRR8RR5R", 0.5f, 36, 0.8f);
    s.bassline(deep, 0, 44, "R---R---", 0.5f, 31, 0.75f);
    s.beat(drum, 0, 4, "X-------x---x-x-", 0.25f, 34, 0.95f);
    s.beat(drum, 4, 16, "X--x--X---x-X-x-", 0.25f, 40, 0.95f);
    s.beat(drum, 20, 8, "X-------x-------", 0.25f, 36, 0.8f);
    s.beat(drum, 28, 15, "X--x--X---x-X-xx", 0.25f, 40, 0.95f);
    s.beat(drum, 43, 1, "X-x-X-x-XxXxXXXX", 0.25f, 41, 0.95f);
    s.beat(back, 12, 8, "----X-------X--o", 0.25f, 55, 0.85f);
    s.beat(back, 28, 16, "----X--o----X-oo", 0.25f, 55, 0.85f);
    s.beat(high, 4, 40, "x-o-x-oo", 0.25f, 60, 0.8f);
    for (int bar : {0, 4, 12, 20, 28, 36}) { s.beat(crash, bar, 1, "X---------------", 0.25f, 60, 0.9f); }
    s.melody(toll, 0, "o3 d1 | r1 | <b-1 | >r1", 0.9f);
    s.melody(toll, 20, "o4 d1 | r1 | r1 | r1 | d1 | r1 | r1 | r1", 0.75f);
    _problems += s.problems();
    return s.render(-17.0f);
}

Stereo victory(int& _problems)
{
    Song s("朝を連れて", 100, 4, 16, 26);
    s.setRoom(2.2f, 0.35f, 1.1f);
    s.chords("D | G/D | D | A | Bm7 | G | Em7 | A | D/F# | G | A | Bm7 | G | A | D | A7sus4");
    Track& lead = s.track({flute, 0.31f, -0.05f, 0.35f, 0.1f});
    Track& string = s.track({koto, 0.27f, -0.3f, 0.3f, 0.12f});
    Track& box = s.track({musicBox, 0.15f, 0.3f, 0.4f, 0.25f, 0.0f, 0.0f, 0.3f});
    Track& bow = s.track({strings, 0.10f, 0.1f, 0.4f, 0.0f, 0.6f});
    Track& warm = s.track({pad, 0.06f, 0.0f, 0.4f, 0.0f, 0.8f});
    Track& low = s.track({pizzicato, 0.42f, 0.0f, 0.15f});
    Track& shake = s.track({shaker, 0.04f, 0.4f, 0.1f});
    Track& deep = s.track({frameDrum, 0.22f, 0.0f, 0.2f});
    s.melody(lead, 0, "o5 d4. a8 b4 a4 | g4. a8 b4 g4 | a4. f+8 d4 f+4 | e2. r4 | f+4. e8 d4 f+4 | g4 b4 >d4< b4 | >e4 d8< b8 g4 b4 | a2. r4 |"
        "a4. b8 >d4 e4 | d4. <b8 g4 b4 | >c+4. <a8 e4 a4 | >d4 c+8 <b8 f+2 | b4 a4 g4 d4 | e4 a4 >c+4 e4 | d2.< a4 | e2 r2", 0.82f);
    s.arpeggio(string, 0, 16, "02134231", 0.5f, 57, 0.7f, 1.4f);
    s.arpeggio(box, 0, 16, "4-5-6-5-4-3-2-3-", 0.25f, 69, 0.7f);
    s.sustain(bow, 8, 8, 57, 0.75f, 3);
    s.sustain(warm, 0, 16, 55, 0.7f);
    s.bassline(low, 0, 16, "R--5R-35", 0.5f, 38, 0.8f);
    s.beat(shake, 0, 16, "x-oox-oo", 0.25f, 60, 0.8f);
    s.beat(deep, 0, 16, "x---o-o-", 0.5f, 45, 0.8f);
    _problems += s.problems();
    return s.render(-19.0f);
}

Stereo defeat(int& _problems)
{
    Song s("消えた灯", 58, 4, 8, 27);
    s.setRoom(4.5f, 0.35f, 1.5f);
    s.setAir(4.0f);
    s.setEcho(0.75f, 0.45f);
    s.chords("Bm | Gmaj7 | D/F# | F#sus4 | Bm | Gmaj7 | Em7 | F#");
    Track& box = s.track({musicBox, 0.30f, 0.05f, 0.5f, 0.35f});
    Track& warm = s.track({pad, 0.10f, 0.0f, 0.5f, 0.0f, 0.9f, 1600.0f});
    Track& low = s.track({bass, 0.20f, 0.0f, 0.1f});
    Track& bow = s.track({strings, 0.08f, -0.1f, 0.55f, 0.0f, 0.6f, 2600.0f});
    s.melody(box, 0, "o5 b4. >f+8 g4 f+4 | d2. r4 | <a4. >d8 f+4 e4 | c+2. r4 | <b4. >f+8 b4 a4 | f+4 d2 r4 | e4. d8 <b4 g4 | a+2. r4", 0.75f);
    s.melody(bow, 4, "o4 b2. >d4 | d2. c+4 | <b2 g2 | f+1", 0.75f);
    s.sustain(warm, 0, 8, 52, 0.75f);
    s.bassline(low, 0, 8, "R-------", 0.5f, 30, 0.7f);
    Track& gale = s.track({nullptr, 1.0f, 0.0f, 0.3f});
    s.wind(gale, 240.0f, 800.0f, 2.0f, 3.0f, 0.02f);
    _problems += s.problems();
    return s.render(-21.0f);
}

/// @brief 依頼を果たしたときの、短いお祝い
Stereo fanfare(int& _problems)
{
    Song s("灯がともった", 126, 4, 3, 28);
    s.setRoom(2.6f, 0.3f, 1.2f);
    s.chords("D | G A | D");
    Track& horn = s.track({brass, 0.24f, -0.05f, 0.35f, 0.0f, 0.3f});
    Track& string = s.track({koto, 0.28f, -0.3f, 0.35f, 0.1f});
    Track& shine = s.track({musicBox, 0.20f, 0.3f, 0.5f, 0.3f});
    Track& bow = s.track({strings, 0.12f, 0.1f, 0.45f, 0.0f, 0.6f});
    Track& low = s.track({bass, 0.26f});
    Track& drum = s.track({taiko, 0.40f, 0.0f, 0.3f});
    Track& crash = s.track({cymbal, 0.10f, 0.2f, 0.4f});
    s.melody(horn, 0, "o5 d8 d8 d8 a4. b8 a8 | b4. a8 a4 >c+4 | d1", 0.9f);
    s.melody(string, 0, "o4 d8 f+8 a8 >d4. e8 d8 | d8 g8 b8 >d8 c+8 <a8 e8 a8 | f+8 a8 >d8 f+8 a2", 0.8f);
    s.melody(shine, 2, "o6 d8 e8 f+8 a8 >d2", 0.8f);
    s.sustain(bow, 0, 3, 57, 0.85f, 3);
    s.bassline(low, 0, 3, "R---", 0.5f, 38, 0.85f);
    s.beat(drum, 0, 2, "X-xxX---x-x-X-xx", 0.25f, 41, 0.9f);
    s.beat(drum, 2, 1, "X---------------", 0.25f, 38, 1.0f);
    s.beat(crash, 2, 1, "X---------------", 0.25f, 60, 0.9f);
    _problems += s.problems();
    return s.render(-17.0f, false);
}

/// @brief 灯が消えたときの、短い知らせ
Stereo lost(int& _problems)
{
    Song s("灯が消えた", 66, 4, 2, 29);
    s.setRoom(3.6f, 0.4f, 1.4f);
    s.chords("Bm Em | F#sus4 Bm");
    Track& box = s.track({musicBox, 0.26f, 0.1f, 0.5f, 0.35f});
    Track& bow = s.track({strings, 0.16f, -0.1f, 0.5f, 0.0f, 0.6f, 2800.0f});
    Track& toll = s.track({bell, 0.16f, 0.0f, 0.6f});
    Track& drum = s.track({taiko, 0.36f, 0.0f, 0.5f});
    s.melody(box, 0, "o5 f+4 d4 e4 <b4 | >c+4 <f+4 b2", 0.8f);
    s.sustain(bow, 0, 2, 50, 0.8f, 3);
    s.melody(toll, 0, "o3 b1 | r2 <b2", 0.85f);
    s.beat(drum, 0, 2, "X---------------o-------x-------", 0.25f, 33, 0.85f);
    _problems += s.problems();
    return s.render(-19.0f, false);
}
} // namespace

std::vector<SongEntry> allSongs()
{
    return {
        {"title", title, "灯のともる夜"},
        {"inn", inn, "灯守の宿"},
        {"depart", depart, "出立"},
        {"forest", forest, "木もれ日の森"},
        {"fungal", fungal, "胞子の谷"},
        {"ruins", ruins, "月影の遺跡"},
        {"mist", mist, "霧灯りの湿原"},
        {"desert", desert, "砂に眠る都"},
        {"volcano", volcano, "炎の炉心"},
        {"ice", ice, "氷晶の回廊"},
        {"clockwork", clockwork, "止まった大時計"},
        {"sanctum", sanctum, "星の聖域"},
        {"abyss", abyss, "夜の底"},
        {"boss", boss, "主"},
        {"yonaka", yonaka, "はじまりの影"},
        {"victory", victory, "朝を連れて"},
        {"defeat", defeat, "消えた灯"},
        {"jingle_victory", fanfare, "灯がともった"},
        {"jingle_defeat", lost, "灯が消えた"},
    };
}
