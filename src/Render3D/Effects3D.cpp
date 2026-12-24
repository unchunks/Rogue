#include "Render3D/Effects3D.h"

#include <algorithm>
#include <cmath>

namespace
{
const Vec3 GOLD(1.0f, 0.72f, 0.22f);
const Vec3 WHITE(1.0f, 1.0f, 1.0f);

Vec3 mixColor(const Vec3& _a, const Vec3& _b, float _t)
{
    return _a + (_b - _a) * _t;
}
} // namespace

float Effects3D::rnd()
{
    mSeed ^= mSeed << 13; mSeed ^= mSeed >> 17; mSeed ^= mSeed << 5;
    return static_cast<float>(mSeed & 0xFFFFFF) / 16777216.0f;
}

Vec3 Effects3D::rndDir()
{
    const float a = rnd() * 2.0f * PI_F, y = rnd() * 2.0f - 1.0f, r = std::sqrt(std::max(0.0f, 1.0f - y * y));
    return {std::cos(a) * r, y, std::sin(a) * r};
}

void Effects3D::clear()
{
    mParticles.clear();
    mFlashes.clear();
    mShake = 0.0f;
}

void Effects3D::light(const Vec3& _pos, const Vec3& _color, float _radius, float _life, float _delay)
{
    if (mFlashes.size() < 24)
    {
        mFlashes.push_back({_pos, _color, _radius, _life, -_delay});
    }
}

void Effects3D::update(float _dt)
{
    mShake = std::max(0.0f, mShake - _dt * (3.0f + mShake * 5.0f));
    for (Flash& f : mFlashes)
    {
        f.age += _dt;
    }
    mFlashes.erase(std::remove_if(mFlashes.begin(), mFlashes.end(), [](const Flash& f) { return f.age >= f.life; }), mFlashes.end());

    for (Particle& p : mParticles)
    {
        if (p.delay > 0.0f)
        {
            p.delay -= _dt;
            continue;
        }
        p.age += _dt;
        p.vel.y -= p.gravity * _dt;
        const float keep = std::exp(-p.drag * _dt);
        p.vel = p.vel * keep;
        p.pos = p.pos + p.vel * _dt;
        if (p.swirl != 0.0f)
        {
            const float a = p.swirl * _dt, c = std::cos(a), s = std::sin(a);
            const float dx = p.pos.x - p.center.x, dz = p.pos.z - p.center.z;
            p.pos.x = p.center.x + dx * c - dz * s;
            p.pos.z = p.center.z + dx * s + dz * c;
        }
        if (p.wobble != 0.0f)
        {
            p.pos.x += std::sin(p.age * 2.3f + p.angle) * p.wobble * _dt;
            p.pos.z += std::cos(p.age * 1.7f + p.angle * 2.0f) * p.wobble * _dt;
        }
        if (p.pos.y < p.floorY + p.size * 0.5f && p.vel.y < 0.0f)
        {
            p.pos.y = p.floorY + p.size * 0.5f;
            p.vel.y *= -0.38f;
            p.vel.x *= 0.6f; p.vel.z *= 0.6f;
            p.spin *= 0.5f;
        }
        p.angle += p.spin * _dt;
        p.tilt += p.spin * 0.7f * _dt;
    }
    mParticles.erase(std::remove_if(mParticles.begin(), mParticles.end(), [](const Particle& p) { return p.age >= p.life; }), mParticles.end());
}

void Effects3D::draw(Renderer3D& _renderer) const
{
    for (const Particle& p : mParticles)
    {
        if (p.delay > 0.0f)
        {
            continue;
        }
        const float t = clamp01(p.age / p.life);
        CubeInstance c;
        c.pos = p.pos;
        c.size = std::max(0.02f, lerp(p.size, p.sizeEnd, t * t));
        c.color = p.colorEnd.x < 0.0f ? p.color : mixColor(p.color, p.colorEnd, t);
        c.emissive = p.emissive;
        c.rotY = p.angle;
        c.rotX = p.tilt;
        c.stretch = p.stretch;
        if (p.glow)
        {
            c.alpha = p.alpha * smoothstepf(0.0f, 0.12f, t) * (1.0f - smoothstepf(0.55f, 1.0f, t));
            _renderer.addGlow(c);
        }
        else
        {
            _renderer.addCube(c);
        }
    }
    for (const Flash& f : mFlashes)
    {
        if (f.age >= 0.0f)
        {
            const float k = 1.0f - f.age / f.life;
            _renderer.addLight({f.pos, f.color * (k * k), f.radius, 0.0f});
        }
    }
}

// ---------------------------------------------------------------- 常設の粒子

void Effects3D::ambient(VoxelWorld& _world, const Vec3& _focus, float _radius, float _dt)
{
    for (AmbientEmitter& e : _world.emitters)
    {
        const float dx = e.pos.x - _focus.x, dz = e.pos.z - _focus.z;
        if (dx * dx + dz * dz > _radius * _radius)
        {
            continue;
        }
        e.carry += e.rate * _dt;
        for (; e.carry >= 1.0f; e.carry -= 1.0f)
        {
            Particle p;
            p.pos = e.pos + Vec3(rnd(-1, 1) * e.extent.x, rnd(-1, 1) * e.extent.y, rnd(-1, 1) * e.extent.z);
            p.color = e.color;
            p.angle = rnd(0, 6.28f);
            switch (e.kind)
            {
            case AmbientEmitter::FLAME:
                p.vel = Vec3(rnd(-1.5f, 1.5f), rnd(8, 14), rnd(-1.5f, 1.5f)); p.size = rnd(1.0f, 1.8f); p.life = rnd(0.35f, 0.6f);
                p.colorEnd = Vec3(e.color.x, e.color.y * 0.35f, e.color.z * 0.2f); p.glow = true; p.spin = 3.0f;
                break;
            case AmbientEmitter::EMBER:
                p.vel = Vec3(rnd(-4, 4), rnd(9, 20), rnd(-4, 4)); p.size = rnd(0.35f, 0.8f); p.life = rnd(0.9f, 2.0f); p.glow = true; p.wobble = 7.0f;
                break;
            case AmbientEmitter::MOTE:
                p.vel = Vec3(rnd(-2, 2), rnd(0.5f, 4), rnd(-2, 2)); p.size = rnd(0.4f, 0.9f); p.life = rnd(2.0f, 4.5f); p.glow = true; p.wobble = 4.0f; p.alpha = 0.8f;
                break;
            case AmbientEmitter::DRIP:
                p.vel = Vec3(0, -4, 0); p.gravity = 90.0f; p.size = 0.6f; p.life = 0.9f; p.emissive = 0.2f; p.stretch = 1.8f;
                break;
            case AmbientEmitter::LEAF:
                p.vel = Vec3(rnd(-3, 6), rnd(-7, -4), rnd(-2, 4)); p.size = rnd(0.7f, 1.2f); p.sizeEnd = 0.5f; p.life = rnd(4, 8); p.wobble = 9.0f; p.spin = rnd(-3, 3); p.stretch = 0.3f; p.floorY = 0.0f;
                break;
            case AmbientEmitter::MIST:
                p.vel = Vec3(rnd(-3, 3), rnd(0.5f, 2.5f), rnd(-3, 3)); p.size = rnd(4, 8); p.sizeEnd = 11.0f; p.life = rnd(2, 4); p.glow = true; p.alpha = 0.05f; p.spin = 0.3f;
                break;
            case AmbientEmitter::SPLASH:
                p.vel = Vec3(rnd(-7, 7), rnd(8, 20), rnd(0, 10)); p.gravity = 46.0f; p.size = rnd(0.5f, 1.2f); p.sizeEnd = 0.3f; p.life = rnd(0.4f, 0.9f); p.emissive = 0.25f;
                break;
            case AmbientEmitter::STAR:
                p.vel = Vec3(0, rnd(2, 7), 0); p.size = rnd(0.4f, 1.0f); p.life = rnd(1.5f, 3.5f); p.glow = true; p.spin = 1.0f;
                break;
            case AmbientEmitter::SMOKE:
                p.vel = Vec3(rnd(1, 4), rnd(6, 10), rnd(-2, 1)); p.size = rnd(1.2f, 2.0f); p.sizeEnd = 4.5f; p.life = rnd(2.5f, 4.5f); p.wobble = 2.0f; p.spin = 0.4f; p.glow = true; p.alpha = 0.10f;
                break;
            default:
                p.vel = Vec3(rnd(-3, 3), rnd(-12, -7), rnd(-3, 3)); p.size = rnd(0.5f, 0.9f); p.sizeEnd = 0.4f; p.life = 6.0f; p.wobble = 5.0f; p.emissive = 0.3f;
                break;
            }
            add(p);
        }
    }
}

void Effects3D::weather(Weather _kind, const Vec3& _focus, float _radius, float _dt)
{
    if (_kind == Weather::NONE)
    {
        return;
    }
    static const float rates[] = {0, 13, 11, 22, 30, 62, 26, 20, 420};
    mWeatherCarry = std::min(mWeatherCarry + rates[static_cast<int>(_kind)] * _dt, 60.0f);
    for (; mWeatherCarry >= 1.0f; mWeatherCarry -= 1.0f)
    {
        Particle p;
        const float a = rnd(0, 2.0f * PI_F), r = std::sqrt(rnd()) * _radius;
        p.pos = _focus + Vec3(std::cos(a) * r, rnd(4, 60), std::sin(a) * r);
        p.angle = rnd(0, 6.28f);
        switch (_kind)
        {
        case Weather::SUNNY:
            if (rnd() < 0.45f)
            {
                const uint32_t leaf[3] = {0x8CC04A, 0xE8B04A, 0xFFB8D0};
                p.color = srgbToLinear(leaf[static_cast<int>(rnd() * 2.99f)]);
                p.pos.y = _focus.y + rnd(45, 80); p.vel = Vec3(rnd(2, 8), rnd(-10, -6), rnd(-2, 4)); p.size = rnd(0.8f, 1.3f); p.sizeEnd = 0.5f; p.life = rnd(6, 9); p.wobble = 10.0f; p.spin = rnd(-3, 3); p.stretch = 0.3f; p.floorY = _focus.y;
            }
            else
            {
                p.color = Vec3(1.0f, 0.85f, 0.45f); p.vel = Vec3(rnd(-2, 3), rnd(-1, 2), rnd(-2, 2)); p.size = rnd(0.3f, 0.7f); p.life = rnd(3, 6); p.glow = true; p.wobble = 4.0f; p.alpha = 0.7f;
            }
            break;
        case Weather::DUST:
            p.color = Vec3(0.75f, 0.82f, 1.0f); p.vel = Vec3(rnd(-2, 2), rnd(-1.5f, 1), rnd(-2, 2)); p.size = rnd(0.25f, 0.55f); p.life = rnd(3, 6); p.glow = true; p.wobble = 3.0f; p.alpha = 0.45f;
            break;
        case Weather::SPORE:
            p.color = rnd() < 0.7f ? Vec3(0.25f, 1.0f, 0.85f) : Vec3(0.7f, 0.4f, 1.0f); p.vel = Vec3(rnd(-2, 2), rnd(1, 5), rnd(-2, 2)); p.size = rnd(0.4f, 1.0f); p.life = rnd(3, 6); p.glow = true; p.wobble = 6.0f; p.alpha = 0.8f;
            break;
        case Weather::ASH:
            p.color = Vec3(1.0f, 0.42f, 0.10f); p.colorEnd = Vec3(0.8f, 0.08f, 0.02f); p.vel = Vec3(rnd(-3, 6), rnd(6, 17), rnd(-4, 4)); p.pos.y = _focus.y + rnd(-4, 30); p.size = rnd(0.3f, 0.9f); p.life = rnd(2, 4.5f); p.glow = true; p.wobble = 9.0f;
            break;
        case Weather::SNOW:
            p.color = Vec3(0.86f, 0.94f, 1.0f); p.pos.y = _focus.y + rnd(50, 90); p.vel = Vec3(rnd(-4, 2), rnd(-16, -9), rnd(-3, 3)); p.size = rnd(0.5f, 1.05f); p.sizeEnd = 0.5f; p.life = rnd(5, 8); p.wobble = 7.0f; p.emissive = 0.35f; p.spin = rnd(-2, 2); p.floorY = _focus.y;
            break;
        case Weather::STARS:
            p.color = rnd() < 0.6f ? Vec3(1.0f, 0.82f, 0.45f) : Vec3(0.6f, 0.6f, 1.0f); p.vel = Vec3(0, rnd(2, 7), 0); p.pos.y = _focus.y + rnd(-6, 40); p.size = rnd(0.35f, 0.95f); p.life = rnd(2.5f, 5); p.glow = true; p.wobble = 2.0f; p.spin = 1.0f;
            break;
        case Weather::PETALS:
            p.color = srgbToLinear(rnd() < 0.7f ? 0xFFB8D0 : 0xFFE8F0); p.pos.y = _focus.y + rnd(40, 90); p.vel = Vec3(rnd(4, 12), rnd(-10, -5), rnd(-3, 4)); p.size = rnd(0.8f, 1.4f); p.sizeEnd = 0.6f; p.life = rnd(6, 9); p.wobble = 12.0f; p.spin = rnd(-4, 4); p.stretch = 0.3f;
            break;
        default: // 雨
            p.color = Vec3(0.45f, 0.6f, 0.9f); p.pos.y = _focus.y + rnd(70, 120); p.vel = Vec3(-14, -190, 6); p.size = 0.5f; p.sizeEnd = 0.5f; p.stretch = 13.0f; p.life = 0.62f; p.glow = true; p.alpha = 0.75f; p.angle = 0.0f;
            break;
        }
        add(p);
    }
}

// ---------------------------------------------------------------- 共通の形

void Effects3D::ring(const Vec3& _pos, const Vec3& _color, float _speed, int _count, float _size, float _life, float _delay)
{
    for (int i = 0; i < _count; ++i)
    {
        const float a = 2.0f * PI_F * i / _count;
        Particle p;
        p.pos = _pos; p.vel = Vec3(std::cos(a) * _speed, 0, std::sin(a) * _speed);
        p.color = _color; p.size = _size; p.life = _life; p.delay = _delay; p.drag = 2.6f; p.glow = true; p.angle = -a; p.alpha = 0.9f;
        add(p);
    }
}

void Effects3D::bolt(const Vec3& _a, const Vec3& _b, const Vec3& _color, float _width, float _delay)
{
    Vec3 prev = _a;
    const float len = length(_b - _a);
    const int steps = std::max(3, static_cast<int>(len / 5.0f));
    for (int i = 1; i <= steps; ++i)
    {
        const float t = static_cast<float>(i) / steps, spread = 3.6f * std::sin(t * PI_F) + 0.6f;
        const Vec3 next = _a + (_b - _a) * t + (i == steps ? Vec3() : Vec3(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)) * spread);
        const Vec3 d = next - prev;
        const int cubes = std::max(2, static_cast<int>(length(d) / (_width * 0.8f)));
        for (int k = 0; k < cubes; ++k)
        {
            Particle p;
            p.pos = prev + d * (static_cast<float>(k) / cubes); p.color = k % 3 == 0 ? WHITE : _color; p.size = _width; p.sizeEnd = _width * 0.4f; p.life = rnd(0.12f, 0.24f); p.delay = _delay; p.glow = true; p.alpha = 1.0f;
            add(p);
        }
        prev = next;
    }
}

void Effects3D::beam(Renderer3D& _renderer, const Vec3& _pos, const Vec3& _color, float _height, float _radius, float _time)
{
    for (int i = 0; i < 7; ++i)
    {
        const float a = _time * 0.5f + i * 2.0f * PI_F / 7.0f, pulse = 0.6f + 0.4f * std::sin(_time * 1.9f + i * 1.7f);
        CubeInstance c;
        c.pos = _pos + Vec3(std::cos(a) * _radius, _height * (0.40f + 0.10f * pulse), std::sin(a) * _radius);
        c.size = 1.3f; c.stretch = _height * (0.6f + 0.35f * pulse) / 1.3f; c.color = _color; c.alpha = 0.20f * pulse; c.rotY = a;
        _renderer.addGlow(c);
    }
    CubeInstance core;
    core.pos = _pos + Vec3(0, _height * 0.42f, 0); core.size = _radius * 1.1f; core.stretch = _height * 0.84f / core.size; core.color = _color; core.alpha = 0.055f + 0.02f * std::sin(_time * 2.3f);
    _renderer.addGlow(core);
}

// ---------------------------------------------------------------- 出来事

void Effects3D::footstep(const Vec3& _pos, const Vec3& _color)
{
    for (int i = 0; i < 3; ++i)
    {
        Particle p;
        p.pos = _pos + Vec3(rnd(-2, 2), 0.6f, rnd(-2, 2)); p.vel = Vec3(rnd(-6, 6), rnd(4, 10), rnd(-6, 6)); p.color = _color; p.size = rnd(0.5f, 1.0f); p.life = rnd(0.25f, 0.45f); p.gravity = 30.0f; p.spin = 6.0f; p.floorY = _pos.y;
        add(p);
    }
}

void Effects3D::hit(const Vec3& _pos, const Vec3& _dir, const Vec3& _color, bool _critical)
{
    const int count = _critical ? 46 : 22;
    for (int i = 0; i < count; ++i)
    {
        Particle p;
        const Vec3 d = normalize(rndDir() + _dir * 1.2f + Vec3(0, 0.5f, 0));
        p.pos = _pos; p.vel = d * rnd(25, _critical ? 95.0f : 62.0f); p.color = i % 3 == 0 ? WHITE : _color; p.colorEnd = _color * 0.5f; p.size = rnd(0.8f, _critical ? 2.2f : 1.6f); p.life = rnd(0.25f, 0.6f); p.drag = 3.0f; p.gravity = 55.0f; p.spin = rnd(-12, 12); p.glow = i % 2 == 0; p.emissive = 1.2f;
        add(p);
    }
    ring(_pos, _critical ? GOLD : _color, _critical ? 85.0f : 55.0f, _critical ? 26 : 16, _critical ? 2.2f : 1.4f, 0.35f);
    light(_pos + Vec3(0, 4, 0), (_critical ? Vec3(9, 6, 2.5f) : _color * 5.0f), _critical ? 95.0f : 64.0f, 0.28f);
    shake(_critical ? 2.4f : 0.9f);
}

void Effects3D::shatter(const VoxelModel& _model, const Vec3& _pos, float _yaw)
{
    const Palette& pal = Palette::Models();
    size_t total = 0;
    for (const ModelPart& part : _model.parts) { total += part.surface.size(); }
    const size_t stride = std::max<size_t>(1, total / 420);
    const float c = std::cos(_yaw), s = std::sin(_yaw);
    size_t index = 0;
    for (const ModelPart& part : _model.parts)
    {
        for (const auto& v : part.surface)
        {
            if (index++ % stride != 0)
            {
                continue;
            }
            const VoxelMaterial& m = pal.get(v.mat);
            const Vec3 l = part.pivot * _model.voxelSize + v.pos;
            Particle p;
            p.pos = _pos + Vec3(l.x * c + l.z * s, std::max(0.5f, l.y), -l.x * s + l.z * c);
            const Vec3 out(p.pos.x - _pos.x, 4.0f, p.pos.z - _pos.z);
            p.vel = normalize(out) * rnd(12, 42) + Vec3(0, rnd(10, 46), 0);
            p.color = srgbToLinear(m.rgb); p.emissive = m.emissive; p.size = _model.voxelSize * rnd(1.3f, 2.4f); p.sizeEnd = 0.1f; p.life = rnd(0.7f, 1.6f); p.gravity = 95.0f; p.spin = rnd(-10, 10); p.floorY = _pos.y;
            add(p);
        }
    }
    for (int i = 0; i < 16; ++i)
    {
        Particle p;
        p.pos = _pos + Vec3(rnd(-4, 4), rnd(2, 10), rnd(-4, 4)); p.vel = Vec3(rnd(-3, 3), rnd(14, 32), rnd(-3, 3)); p.color = Vec3(0.7f, 0.85f, 1.0f); p.size = rnd(0.6f, 1.4f); p.life = rnd(0.8f, 1.5f); p.glow = true; p.wobble = 6.0f;
        add(p);
    }
    light(_pos + Vec3(0, 8, 0), Vec3(4, 4.4f, 6), 70.0f, 0.4f);
    shake(1.2f);
}

void Effects3D::heal(const Vec3& _pos)
{
    for (int i = 0; i < 34; ++i)
    {
        const float a = rnd(0, 6.28f), r = rnd(3, 8);
        Particle p;
        p.pos = _pos + Vec3(std::cos(a) * r, rnd(0, 3), std::sin(a) * r); p.vel = Vec3(0, rnd(12, 28), 0); p.color = i % 4 == 0 ? WHITE : Vec3(0.25f, 1.0f, 0.45f); p.size = rnd(0.6f, 1.5f); p.life = rnd(0.6f, 1.2f); p.delay = rnd(0, 0.25f); p.glow = true; p.center = _pos; p.swirl = 2.6f;
        add(p);
    }
    ring(_pos + Vec3(0, 1, 0), Vec3(0.3f, 1.0f, 0.5f), 34.0f, 20, 1.2f, 0.6f);
    light(_pos + Vec3(0, 8, 0), Vec3(1.2f, 5.5f, 2.2f), 70.0f, 0.7f);
}

void Effects3D::levelUp(const Vec3& _pos)
{
    for (int i = 0; i < 80; ++i)
    {
        const float a = rnd(0, 6.28f), r = rnd(2, 9);
        Particle p;
        p.pos = _pos + Vec3(std::cos(a) * r, 0, std::sin(a) * r); p.vel = Vec3(0, rnd(26, 70), 0); p.color = i % 3 == 0 ? Vec3(0.4f, 0.85f, 1.0f) : GOLD; p.size = rnd(0.7f, 1.8f); p.stretch = rnd(1, 4); p.life = rnd(0.6f, 1.3f); p.delay = rnd(0, 0.5f); p.glow = true; p.center = _pos; p.swirl = 3.6f;
        add(p);
    }
    for (int i = 0; i < 3; ++i) { ring(_pos + Vec3(0, 1.0f + i * 3.0f, 0), GOLD, 60.0f, 28, 1.6f, 0.7f, i * 0.16f); }
    light(_pos + Vec3(0, 14, 0), Vec3(9, 6.5f, 2.4f), 120.0f, 1.1f);
}

void Effects3D::pickup(const Vec3& _pos, const Vec3& _color)
{
    for (int i = 0; i < 20; ++i)
    {
        Particle p;
        const Vec3 d = rndDir();
        p.pos = _pos + Vec3(0, 5, 0); p.vel = Vec3(d.x * 18, rnd(12, 40), d.z * 18); p.color = i % 3 == 0 ? WHITE : _color; p.size = rnd(0.6f, 1.3f); p.life = rnd(0.4f, 0.8f); p.gravity = 40.0f; p.glow = true; p.spin = 4.0f;
        add(p);
    }
    light(_pos + Vec3(0, 7, 0), _color * 4.5f, 52.0f, 0.4f);
}

void Effects3D::rescue(const Vec3& _pos)
{
    levelUp(_pos);
    for (int i = 0; i < 60; ++i)
    {
        const float a = rnd(0, 6.28f), r = rnd(0, 6);
        Particle p;
        p.pos = _pos + Vec3(std::cos(a) * r, rnd(0, 12), std::sin(a) * r); p.vel = Vec3(0, rnd(40, 120), 0); p.color = Vec3(0.55f, 0.95f, 1.0f); p.size = rnd(0.8f, 1.6f); p.stretch = 6.0f; p.life = rnd(0.5f, 1.1f); p.delay = rnd(0, 0.6f); p.glow = true; p.alpha = 0.7f;
        add(p);
    }
}

void Effects3D::faint(const Vec3& _pos)
{
    for (int i = 0; i < 24; ++i)
    {
        Particle p;
        p.pos = _pos + Vec3(rnd(-5, 5), rnd(1, 8), rnd(-5, 5)); p.vel = Vec3(rnd(-4, 4), rnd(5, 14), rnd(-4, 4)); p.color = Vec3(0.5f, 0.6f, 0.8f); p.size = rnd(1, 2.2f); p.sizeEnd = 3.0f; p.life = rnd(0.6f, 1.2f); p.glow = true; p.alpha = 0.25f;
        add(p);
    }
}

void Effects3D::warp(const Vec3& _pos)
{
    for (int i = 0; i < 70; ++i)
    {
        const float a = rnd(0, 6.28f), r = rnd(4, 13);
        Particle p;
        p.pos = _pos + Vec3(std::cos(a) * r, rnd(0, 4), std::sin(a) * r); p.vel = Vec3(-std::cos(a) * r * 0.7f, rnd(16, 46), -std::sin(a) * r * 0.7f); p.color = i % 2 ? Vec3(0.75f, 0.35f, 1.0f) : Vec3(0.3f, 0.8f, 1.0f); p.size = rnd(0.7f, 1.7f); p.life = rnd(0.5f, 1.1f); p.delay = rnd(0, 0.3f); p.glow = true; p.center = _pos; p.swirl = 6.0f;
        add(p);
    }
    light(_pos + Vec3(0, 8, 0), Vec3(5, 2.6f, 8), 90.0f, 0.8f);
}

void Effects3D::trap(TRAP_TYPE _type, const Vec3& _pos)
{
    const Vec3 up = _pos + Vec3(0, 6, 0);
    switch (_type)
    {
    case TRAP_WARP:
        warp(_pos);
        return;
    case TRAP_BLAST:
        for (int i = 0; i < 150; ++i)
        {
            Particle p;
            const Vec3 d = rndDir();
            p.pos = up; p.vel = Vec3(d.x, std::fabs(d.y) * 1.1f, d.z) * rnd(30, 130); p.color = i % 4 == 0 ? Vec3(1.0f, 0.9f, 0.6f) : Vec3(1.0f, 0.42f, 0.08f); p.colorEnd = Vec3(0.25f, 0.05f, 0.03f); p.size = rnd(1.4f, 4.0f); p.life = rnd(0.3f, 0.9f); p.drag = 3.4f; p.gravity = 20.0f; p.spin = rnd(-8, 8); p.glow = i % 3 != 0; p.emissive = 2.0f; p.floorY = _pos.y;
            add(p);
        }
        ring(_pos + Vec3(0, 2, 0), Vec3(1.0f, 0.6f, 0.2f), 150.0f, 44, 3.0f, 0.5f);
        light(up, Vec3(16, 7, 2), 150.0f, 0.55f);
        shake(5.0f);
        return;
    default:
        break;
    }
    const Vec3 color = _type == TRAP_POISON ? Vec3(0.62f, 0.18f, 0.95f) : _type == TRAP_SLEEP ? Vec3(0.45f, 0.65f, 1.0f) : Vec3(1.0f, 0.2f, 0.2f);
    for (int i = 0; i < 60; ++i)
    {
        const Vec3 d = rndDir();
        Particle p;
        p.pos = _pos + Vec3(d.x * 5, 1, d.z * 5); p.vel = Vec3(d.x * 14, rnd(6, 26), d.z * 14); p.color = color; p.size = rnd(1.2f, 3.0f); p.sizeEnd = 3.4f; p.life = rnd(0.7f, 1.5f); p.drag = 1.4f; p.glow = true; p.alpha = 0.32f; p.spin = 1.0f;
        add(p);
    }
    ring(_pos + Vec3(0, 1, 0), color, 60.0f, 24, 1.8f, 0.5f);
    light(up, color * 6.0f, 80.0f, 0.7f);
    shake(1.4f);
}

void Effects3D::ability(const Vec3& _pos, const Vec3& _color)
{
    for (int i = 0; i < 30; ++i)
    {
        const float a = 2.0f * PI_F * i / 30.0f;
        Particle p;
        p.pos = _pos + Vec3(std::cos(a) * 9, 1 + i * 0.4f, std::sin(a) * 9); p.vel = Vec3(0, 8, 0); p.color = _color; p.size = 1.3f; p.life = 0.8f; p.delay = i * 0.012f; p.glow = true; p.center = _pos; p.swirl = 7.0f;
        add(p);
    }
    light(_pos + Vec3(0, 8, 0), _color * 5.0f, 70.0f, 0.6f);
}

void Effects3D::confetti(const Vec3& _pos, float _spread)
{
    const uint32_t colors[6] = {0xFF5A6E, 0xFFC83C, 0x5AD27A, 0x4AA8FF, 0xC07AFF, 0xFFFFFF};
    for (int i = 0; i < 14; ++i)
    {
        Particle p;
        p.pos = _pos + Vec3(rnd(-1, 1) * _spread, rnd(-4, 6), rnd(-1, 1) * _spread); p.vel = Vec3(rnd(-10, 10), rnd(-16, -8), rnd(-8, 8)); p.color = srgbToLinear(colors[static_cast<int>(rnd() * 5.99f)]); p.size = rnd(0.9f, 1.6f); p.sizeEnd = 0.8f; p.life = rnd(4, 7); p.wobble = 14.0f; p.spin = rnd(-9, 9); p.stretch = 0.25f; p.emissive = 0.25f;
        add(p);
    }
}

// ---------------------------------------------------------------- わざ

Vec3 Effects3D::skillColor(int _skillId)
{
    switch (_skillId)
    {
    case SKILL_THUNDER_SHOCK: case SKILL_THUNDERBOLT: return {1.0f, 0.86f, 0.18f};
    case SKILL_HEAL_PULSE: case SKILL_HEAL_BELL: return {0.3f, 1.0f, 0.5f};
    case SKILL_DRAGON_BREATH: return {0.45f, 0.35f, 1.0f};
    case SKILL_FLAMETHROWER: return {1.0f, 0.40f, 0.08f};
    case SKILL_HYDRO_PUMP: return {0.16f, 0.52f, 1.0f};
    case SKILL_GIGA_DRAIN: return {0.35f, 1.0f, 0.25f};
    case SKILL_SLEEP_POWDER: return {0.45f, 0.75f, 1.0f};
    case SKILL_SLUDGE_BOMB: return {0.62f, 0.16f, 0.90f};
    case SKILL_EARTHQUAKE: return {0.85f, 0.55f, 0.25f};
    case SKILL_ICE_BEAM: return {0.5f, 0.88f, 1.0f};
    case SKILL_AGILITY: return {0.4f, 0.9f, 1.0f};
    case SKILL_IRON_TAIL: return {0.75f, 0.85f, 1.0f};
    case SKILL_DOUBLE_EDGE: return {1.0f, 0.75f, 0.35f};
    default: return {1.0f, 0.92f, 0.75f};
    }
}

void Effects3D::skill(int _skillId, const Vec3& _from, const Vec3& _dir, int _tiles)
{
    const Vec3 color = skillColor(_skillId);
    const Vec3 mouth = _from + Vec3(0, 7, 0) + _dir * 7.0f;
    const Vec3 side(_dir.z, 0, -_dir.x);
    const float reach = std::max(1, _tiles) * 16.0f;
    const Vec3 tip = _from + Vec3(0, 7, 0) + _dir * reach;
    light(mouth, color * 6.0f, 80.0f, 0.5f);

    switch (_skillId)
    {
    case SKILL_THUNDER_SHOCK:
        for (int i = 0; i < 4; ++i) { bolt(mouth, tip + Vec3(rnd(-4, 4), rnd(-3, 5), rnd(-4, 4)), color, 1.2f, i * 0.07f); }
        light(tip, color * 9.0f, 100.0f, 0.4f);
        shake(1.2f);
        break;
    case SKILL_THUNDERBOLT:
        for (int t = 0; t < 8; ++t) // 周囲8マスへの落雷
        {
            const float a = t * PI_F / 4.0f, r = t % 2 ? 22.6f : 16.0f, delay = t * 0.035f;
            const Vec3 ground = _from + Vec3(std::sin(a) * r, 0, std::cos(a) * r);
            for (int i = 0; i < 2; ++i) { bolt(ground + Vec3(rnd(-10, 10), 78, rnd(-10, 10)), ground, color, 1.8f, delay + i * 0.08f); }
            ring(ground + Vec3(0, 1, 0), color, 40.0f, 14, 1.4f, 0.4f, delay);
        }
        light(_from + Vec3(0, 20, 0), Vec3(16, 14, 6), 150.0f, 0.5f);
        shake(3.2f);
        break;
    case SKILL_HEAL_PULSE:
        heal(_from);
        ring(_from + Vec3(0, 6, 0), color, 70.0f, 30, 1.7f, 0.7f, 0.1f);
        break;
    case SKILL_HEAL_BELL:
        for (int i = 0; i < 4; ++i) { ring(_from + Vec3(0, 10, 0), i % 2 ? GOLD : color, 55.0f + i * 18.0f, 32, 1.5f, 0.9f, i * 0.16f); }
        heal(_from);
        break;
    case SKILL_FLAMETHROWER:
    case SKILL_DRAGON_BREATH:
        for (int i = 0; i < 170; ++i)
        {
            Particle p;
            const float speed = reach / 0.5f * rnd(0.75f, 1.1f);
            p.pos = mouth; p.vel = _dir * speed + side * rnd(-14, 14) + Vec3(0, rnd(-8, 16), 0); p.color = i % 5 == 0 ? Vec3(1.0f, 0.95f, 0.7f) : color; p.colorEnd = _skillId == SKILL_FLAMETHROWER ? Vec3(0.7f, 0.05f, 0.02f) : Vec3(0.85f, 0.15f, 0.8f); p.size = rnd(0.9f, 1.8f); p.sizeEnd = rnd(3.5f, 6.5f); p.life = rnd(0.35f, 0.55f); p.delay = rnd(0, 0.38f); p.glow = true; p.alpha = 0.62f; p.spin = rnd(-8, 8); p.drag = 0.8f;
            add(p);
        }
        for (int i = 1; i <= 3; ++i) { light(mouth + _dir * (reach * i / 3.0f), color * 8.0f, 100.0f, 0.6f, i * 0.07f); }
        shake(1.6f);
        break;
    case SKILL_HYDRO_PUMP:
        for (int i = 0; i < 190; ++i)
        {
            Particle p;
            const float a = i * 0.7f, r = rnd(0.5f, 3.2f);
            p.pos = mouth + side * (std::cos(a) * r) + Vec3(0, std::sin(a) * r, 0); p.vel = _dir * (reach / 0.36f) * rnd(0.9f, 1.1f); p.color = i % 4 == 0 ? Vec3(0.8f, 0.95f, 1.0f) : color; p.size = rnd(1.3f, 2.8f); p.sizeEnd = 1.0f; p.life = rnd(0.3f, 0.42f); p.delay = rnd(0, 0.36f); p.emissive = 0.8f; p.glow = i % 2 == 0; p.alpha = 0.7f; p.spin = 6.0f;
            add(p);
        }
        for (int i = 0; i < 60; ++i)
        {
            const Vec3 d = rndDir();
            Particle p;
            p.pos = tip; p.vel = Vec3(d.x * 45, rnd(15, 60), d.z * 45); p.color = Vec3(0.55f, 0.85f, 1.0f); p.size = rnd(0.7f, 1.7f); p.life = rnd(0.4f, 0.9f); p.delay = 0.32f + rnd(0, 0.25f); p.gravity = 110.0f; p.emissive = 0.5f; p.floorY = _from.y;
            add(p);
        }
        shake(2.2f);
        break;
    case SKILL_ICE_BEAM:
        for (int i = 0; i < 150; ++i)
        {
            const float t = static_cast<float>(i) / 150.0f;
            Particle p;
            p.pos = mouth + (tip - mouth) * t + Vec3(rnd(-1, 1), rnd(-1, 1), rnd(-1, 1)); p.color = i % 3 == 0 ? WHITE : color; p.size = rnd(1.2f, 2.6f); p.life = rnd(0.35f, 0.7f); p.delay = t * 0.12f; p.glow = true; p.spin = 3.0f; p.vel = rndDir() * 3.0f;
            add(p);
        }
        for (int t = 1; t <= std::max(1, _tiles); ++t) // 床から立ち上がる氷柱
        {
            const Vec3 ground = _from + _dir * (t * 16.0f);
            for (int i = 0; i < 12; ++i)
            {
                Particle p;
                const float a = rnd(0, 6.28f), r = rnd(1, 6);
                p.pos = ground + Vec3(std::cos(a) * r, rnd(1, 4), std::sin(a) * r); p.color = Vec3(0.6f, 0.88f, 1.0f); p.size = rnd(1.2f, 2.4f); p.sizeEnd = 0.2f; p.stretch = rnd(2, 5); p.life = rnd(0.7f, 1.2f); p.delay = 0.1f + t * 0.06f; p.emissive = 0.9f; p.angle = a; p.tilt = rnd(-0.4f, 0.4f);
                add(p);
            }
        }
        light(tip, color * 8.0f, 110.0f, 0.7f, 0.1f);
        break;
    case SKILL_GIGA_DRAIN:
        for (int i = 0; i < 90; ++i) // 相手から自分へ吸い込む
        {
            Particle p;
            const float life = rnd(0.5f, 0.85f);
            p.pos = tip + Vec3(rnd(-6, 6), rnd(-4, 7), rnd(-6, 6)); p.vel = (mouth - p.pos) * (1.0f / life); p.color = i % 4 == 0 ? Vec3(0.9f, 1.0f, 0.6f) : color; p.size = rnd(1.0f, 2.2f); p.sizeEnd = 0.6f; p.life = life; p.delay = rnd(0, 0.35f); p.glow = true; p.wobble = 22.0f;
            add(p);
        }
        light(tip, color * 6.0f, 80.0f, 0.5f);
        break;
    case SKILL_SLEEP_POWDER:
        for (int i = 0; i < 120; ++i)
        {
            Particle p;
            p.pos = _from + Vec3(rnd(-24, 24), rnd(4, 22), rnd(-24, 24)); // 周囲8マス
            p.vel = Vec3(rnd(-4, 4), rnd(-9, -2), rnd(-4, 4)); p.color = i % 3 == 0 ? Vec3(0.85f, 0.7f, 1.0f) : color; p.size = rnd(0.6f, 1.3f); p.life = rnd(0.8f, 1.6f); p.delay = rnd(0, 0.3f); p.glow = true; p.wobble = 9.0f;
            add(p);
        }
        break;
    case SKILL_SLUDGE_BOMB:
        for (int i = 0; i < 26; ++i)
        {
            Particle p;
            p.pos = mouth; p.vel = _dir * (reach / 0.45f) * rnd(0.8f, 1.1f) + Vec3(0, rnd(24, 40), 0) + side * rnd(-8, 8); p.gravity = 150.0f; p.color = i % 3 ? color : Vec3(0.3f, 0.06f, 0.45f); p.size = rnd(2, 4); p.sizeEnd = 1.4f; p.life = rnd(0.45f, 0.6f); p.spin = 7.0f; p.emissive = 0.5f; p.floorY = _from.y;
            add(p);
        }
        for (int i = 0; i < 60; ++i)
        {
            const Vec3 d = rndDir();
            Particle p;
            p.pos = tip - Vec3(0, 5, 0); p.vel = Vec3(d.x * 42, rnd(8, 44), d.z * 42); p.color = color; p.size = rnd(1, 2.6f); p.life = rnd(0.5f, 1.0f); p.delay = 0.42f; p.gravity = 90.0f; p.emissive = 0.6f; p.floorY = _from.y;
            add(p);
        }
        light(tip, color * 7.0f, 90.0f, 0.5f, 0.42f);
        shake(1.6f);
        break;
    case SKILL_EARTHQUAKE:
        for (int w = 0; w < 4; ++w)
        {
            const int count = 18 + w * 12;
            for (int i = 0; i < count; ++i)
            {
                const float a = 2.0f * PI_F * i / count + w * 0.2f, r = 10.0f + w * 12.0f;
                Particle p;
                p.pos = _from + Vec3(std::cos(a) * r, 0.5f, std::sin(a) * r); p.vel = Vec3(std::cos(a) * 6, rnd(26, 52), std::sin(a) * 6); p.gravity = 140.0f; p.color = i % 3 ? Vec3(0.30f, 0.20f, 0.12f) : Vec3(0.48f, 0.36f, 0.22f); p.size = rnd(1.6f, 4.0f); p.sizeEnd = 0.8f; p.life = rnd(0.5f, 0.9f); p.delay = w * 0.10f; p.spin = rnd(-7, 7); p.floorY = _from.y;
                add(p);
            }
            ring(_from + Vec3(0, 1.5f, 0), color, 70.0f + w * 24.0f, 30, 2.2f, 0.5f, w * 0.10f);
        }
        shake(6.5f);
        break;
    case SKILL_AGILITY:
        for (int i = 0; i < 70; ++i)
        {
            const float a = rnd(0, 6.28f), r = rnd(5, 11);
            Particle p;
            p.pos = _from + Vec3(std::cos(a) * r, rnd(0, 15), std::sin(a) * r); p.vel = Vec3(0, rnd(6, 20), 0); p.color = i % 3 ? color : WHITE; p.size = 0.8f; p.stretch = rnd(3, 8); p.life = rnd(0.35f, 0.7f); p.delay = rnd(0, 0.35f); p.glow = true; p.center = _from; p.swirl = 12.0f;
            add(p);
        }
        break;
    case SKILL_SLASH:
    case SKILL_FURY_SWIPES:
    case SKILL_IRON_TAIL:
    {
        // 弧を描く斬撃
        const int slashes = _skillId == SKILL_FURY_SWIPES ? 4 : _skillId == SKILL_SLASH ? 2 : 1;
        for (int k = 0; k < slashes; ++k)
        {
            const float tilt = (k % 2 ? -1.0f : 1.0f) * rnd(0.35f, 0.95f), width = _skillId == SKILL_IRON_TAIL ? 3.2f : 1.7f;
            const Vec3 c = _from + _dir * 15.0f + Vec3(0, 8, 0);
            for (int i = 0; i < 40; ++i)
            {
                const float u = i / 39.0f * 2.0f - 1.0f;
                Particle p;
                p.pos = c + side * (u * 12.0f) + Vec3(0, u * 11.0f * tilt, 0) - _dir * (u * u * 6.0f); p.vel = _dir * 12.0f; p.color = std::fabs(u) < 0.55f ? WHITE : color; p.size = width * (1.0f - u * u * 0.8f); p.life = 0.26f; p.delay = k * 0.09f + (u + 1.0f) * 0.05f; p.glow = true; p.stretch = 1.4f;
                add(p);
            }
            light(c, color * 6.0f, 70.0f, 0.25f, k * 0.09f);
        }
        shake(_skillId == SKILL_IRON_TAIL ? 2.6f : 1.4f);
        break;
    }
    default: // たいあたり・すてみタックルなどの突進
        for (int i = 0; i < 46; ++i)
        {
            Particle p;
            p.pos = _from + Vec3(rnd(-5, 5), rnd(1, 13), rnd(-5, 5)) - _dir * rnd(0, 8); p.vel = _dir * rnd(50, 120); p.color = i % 3 ? color : WHITE; p.size = rnd(0.6f, 1.2f); p.life = rnd(0.2f, 0.42f); p.delay = rnd(0, 0.12f); p.glow = true;
            add(p);
        }
        ring(_from + _dir * 14.0f + Vec3(0, 7, 0), color, 80.0f, 24, 2.0f, 0.4f, 0.12f);
        light(_from + _dir * 14.0f + Vec3(0, 8, 0), color * 7.0f, 90.0f, 0.4f, 0.12f);
        shake(_skillId == SKILL_DOUBLE_EDGE ? 3.4f : 1.8f);
        break;
    }
}

void Effects3D::skillHit(int _skillId, const Vec3& _pos)
{
    hit(_pos, Vec3(0, 0.4f, 0), skillColor(_skillId), false);
}
