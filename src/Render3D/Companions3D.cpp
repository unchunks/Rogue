#include "Render3D/CreatureTools.h"

namespace
{
using namespace creature;

/// @brief 石灯籠の精。火袋の窓が目になっている
ModelPtr makeStoneLantern()
{
    const Mat stone = modelMat(0xA9ADB2, 0.0f, 0.15f), dark = modelMat(0x7C8288, 0.0f, 0.15f), pale = modelMat(0xC8CCCE, 0.0f, 0.15f), moss = modelMat(0x6E9A48, 0, 0.1f, MAT_LEAF);
    const Mat fire = modelMat(0xFFC45A, 5.0f), hot = modelMat(0xFFF0B8, 6.5f), rope = modelMat(0xE8DCC0), paper = modelMat(0xF6F6F0, 0.15f);
    const auto rock = [&](const Vec3& p) { const int h = cellHash(p, 11) % 11; return h == 0 ? dark : h < 3 ? pale : stone; };
    ModelBuilder b("stonelantern");
    for (const float s : {-1.0f, 1.0f})
    {
        b.part(s < 0 ? Role::LEG_L : Role::LEG_R, {2.6f * s, 3.0f, 0}).fill({2.6f * s - 2.2f, 0, -2.2f}, {2.6f * s + 2.2f, 3.4f, 2.8f}, [&](Vec3 p) { return static_cast<int>(rock(p)); });
    }
    b.part(Role::BODY, {0, 3, 0}).fill({-6, 2.6f, -6}, {6, 10, 6}, [&](Vec3 p) { // 竿と台
        const float e = std::max(std::fabs(p.x), std::fabs(p.z)), c = std::fabs(p.x) + std::fabs(p.z);
        const float half = p.y < 4.4f ? 5.2f : p.y > 8.6f ? 5.2f : 3.3f;
        return e < half && c < half * 1.6f ? static_cast<int>(rock(p)) : 0;
    });
    b.fill({-5, 5.6f, -5}, {5, 7.4f, 5}, [&](Vec3 p) { // しめ縄
        const float d = std::sqrt(p.x * p.x + p.z * p.z);
        return std::fabs(d - 4.0f) < 0.9f ? static_cast<int>(rope) : 0;
    });
    for (const float x : {-2.0f, 0.0f, 2.0f})
    {
        b.box({x - 0.6f, 3.8f, 4.2f}, {x + 0.6f, 5.8f, 4.7f}, paper);
    }
    b.part(Role::HEAD, {0, 9.6f, 0}).fill({-6, 9.4f, -6}, {6, 15.6f, 6}, [&](Vec3 p) { // 火袋
        const float ax = std::fabs(p.x), az = std::fabs(p.z), e = std::max(ax, az);
        if (e > 4.4f)
        {
            return 0;
        }
        const bool eye = az > ax && sq((ax - 2.0f) / 1.3f) + sq((p.y - 12.4f) / 1.7f) < 1.0f;
        const bool side = ax > az && az < 2.0f && std::fabs(p.y - 12.4f) < 1.8f;
        return static_cast<int>(eye || side ? (e > 3.6f ? 0 : sq((ax - 2.0f) / 0.7f) + sq((p.y - 12.0f) / 0.9f) < 1.0f ? hot : fire) : e > 3.0f ? rock(p) : fire);
    });
    b.fill({-9, 15, -9}, {9, 22, 9}, [&](Vec3 p) { // 笠
        const float ax = std::fabs(p.x), az = std::fabs(p.z), e = std::max(ax, az), corner = std::min(ax, az);
        const float base = 15.2f + corner * corner * 0.024f, t = (p.y - base) / 4.6f;
        if (t < 0.0f || t > 1.0f || e > 1.8f + 5.6f * std::pow(1.0f - t, 1.4f))
        {
            return 0;
        }
        const float n = valueNoise(p.x * 0.6f + 9, p.y * 0.6f, p.z * 0.6f + 9, 4);
        return static_cast<int>(n > 0.56f && t > 0.12f ? moss : rock(p));
    });
    b.ellipsoid({0, 21.4f, 0}, {1.7f, 1.9f, 1.7f}, stone).ellipsoid({0, 23.4f, 0}, {0.7f, 0.9f, 0.7f}, pale);
    return b.build();
}

/// @brief 灯蛾。羽に星座の模様がある
ModelPtr makeLampMoth()
{
    const Mat fur = modelMat(0xEDE4F6), furDark = modelMat(0xB9A4D8), wing = modelMat(0x5A4AA0), wingDark = modelMat(0x36306E), rim = modelMat(0xC9A6F2, 0.3f);
    const Mat star = modelMat(0xFFE9A0, 4.5f), line = modelMat(0x9FB4FF, 1.4f), ink = modelMat(0x14161F), shine = modelMat(0xFFFFFF, 0.8f), glow = modelMat(0xFFC45A, 5.0f);
    ModelBuilder b("lampmoth");
    b.model().floats = true;
    b.part(Role::BODY, {0, 8, 0}).fill({-4, 1, -6}, {4, 11, 5}, [&](Vec3 p) {
        const float n = valueNoise(p.x * 1.3f + 9, p.y * 1.3f + 9, p.z * 1.3f + 9, 7) * 0.5f;
        if (ellipse(p, {0, 8.0f, 0.6f}, {3.0f, 2.8f, 2.8f}) <= 0.75f + n)
        {
            return static_cast<int>(fur);
        }
        if (ellipse(p, {0, 4.6f, -2.0f}, {2.0f, 3.4f, 2.0f}) <= 1.0f)
        {
            return static_cast<int>(p.y < 3.2f ? glow : static_cast<int>(p.y * 0.9f) % 2 == 0 ? furDark : fur);
        }
        return 0;
    });
    b.part(Role::HEAD, {0, 10, 1.6f}).ellipsoid({0, 11.8f, 2.4f}, {3.0f, 2.7f, 2.7f}, fur);
    eyes(b, 1.6f, 11.8f, 2.6f, 1.0f, 1.4f, ink);
    b.paint({-3, 12.1f, 3}, {3, 12.8f, 8}, [&](Vec3 p, Mat m) { return m == ink && std::fabs(std::fabs(p.x) - 1.4f) < 0.35f ? static_cast<int>(shine) : 0; });
    for (const float s : {-1.0f, 1.0f})
    {
        tube(b, {{1.0f * s, 14.0f, 2.6f}, {2.8f * s, 16.6f, 3.4f}, {5.2f * s, 17.4f, 3.8f}}, 0.45f, 0.4f, furDark); // 羽毛のような触角
        for (int k = 0; k < 4; ++k)
        {
            const float t = 0.3f + k * 0.2f;
            const Vec3 c(lerp(1.4f, 5.0f, t) * s, 14.6f + 2.8f * t, 2.8f + t);
            b.limb(c, c + Vec3(0.2f * s, 1.5f, 0.3f), 0.35f, 0.3f, furDark);
        }
        // 上の羽と下の羽。羽ばたきは手足と同じ動きに乗せる
        b.part(s < 0 ? Role::ARM_L : Role::TENTACLE, {2.0f * s, 9.0f, -0.4f}, s).fill({s < 0 ? -15.0f : 1.0f, 0, -2.4f}, {s < 0 ? -1.0f : 15.0f, 19, 0.8f}, [&](Vec3 p) {
            const float ax = std::fabs(p.x);
            const float thick = std::fabs(p.z + 0.4f + (ax - 2.0f) * 0.08f);
            if (thick > 0.55f)
            {
                return 0;
            }
            const float upper = sq((ax - 7.6f) / 6.6f) + sq((p.y - 11.6f - (ax - 4.0f) * 0.42f) / 4.6f);
            const float lower = sq((ax - 5.4f) / 4.4f) + sq((p.y - 5.0f) / 4.2f);
            const float e = std::min(upper, lower);
            if (e > 1.0f)
            {
                return 0;
            }
            if (e > 0.80f)
            {
                return static_cast<int>(rim);
            }
            // 星座: 決まった点と、それを結ぶ細い線
            static const Vec3 dots[5] = {{5.0f, 10.4f, 0}, {7.6f, 13.8f, 0}, {10.8f, 13.0f, 0}, {8.6f, 10.6f, 0}, {5.4f, 5.2f, 0}};
            for (const Vec3& d : dots)
            {
                if (sq(ax - d.x) + sq(p.y - d.y) < 0.8f) { return static_cast<int>(star); }
            }
            for (int k = 0; k + 1 < 5; ++k)
            {
                const Vec3 q(ax, p.y, 0), ab = dots[k + 1] - dots[k];
                const float t = clamp01(dot(q - dots[k], ab) / dot(ab, ab));
                if (length(q - (dots[k] + ab * t)) < 0.36f) { return static_cast<int>(line); }
            }
            return static_cast<int>(e > 0.5f ? wingDark : wing);
        });
    }
    return b.build();
}

/// @brief 雪鷺。長い脚と、しなやかな首
ModelPtr makeSnowHeron()
{
    const Mat white = modelMat(0xF2F7FC, 0.0f, 0.2f), blue = modelMat(0xBFDDF2, 0.0f, 0.2f), ice = modelMat(0x8FE0FF, 1.6f, 0.9f), leg = modelMat(0x3A4458);
    const Mat beak = modelMat(0xF0B84A), ink = modelMat(0x14161F), red = modelMat(0xE05A5A);
    ModelBuilder b("snowheron");
    for (const float s : {-1.0f, 1.0f})
    {
        b.part(s < 0 ? Role::LEG_L : Role::LEG_R, {1.5f * s, 8.4f, -0.4f}).limb({1.5f * s, 8.4f, -0.4f}, {1.5f * s, 4.4f, -1.2f}, 0.6f, 0.5f, leg).limb({1.5f * s, 4.4f, -1.2f}, {1.5f * s, 0.6f, 0.2f}, 0.5f, 0.5f, leg);
        b.box({1.5f * s - 0.9f, 0, -0.6f}, {1.5f * s + 0.9f, 0.8f, 2.4f}, leg);
    }
    b.part(Role::BODY, {0, 8, 0}).ellipsoid({0, 10.4f, -1.0f}, {3.5f, 3.2f, 5.2f}, white);
    b.fill({-5, 6, -13}, {5, 13, -3}, [&](Vec3 p) { // 氷の尾羽
        const float t = (-3.6f - p.z) / 8.0f;
        if (t < 0.0f || t > 1.0f)
        {
            return 0;
        }
        const float y = 10.0f - t * 2.6f, w = 2.6f + t * 1.6f;
        return std::fabs(p.y - y) < 0.7f && std::fabs(p.x) < w && std::fabs(std::sin(p.x * 1.7f)) > t * 0.5f ? static_cast<int>(t > 0.55f ? ice : t > 0.3f ? blue : white) : 0;
    });
    for (const float s : {-1.0f, 1.0f})
    {
        b.part(s < 0 ? Role::ARM_L : Role::TENTACLE, {3.0f * s, 12.0f, 1.0f}, s).fill({s < 0 ? -5.4f : 2.2f, 6, -8}, {s < 0 ? -2.2f : 5.4f, 14, 3.4f}, [&](Vec3 p) { // たたんだ翼
            const float e = sq((std::fabs(p.x) - 3.6f) / 1.3f) + sq((p.y - 11.0f - p.z * 0.16f) / 2.9f) + sq((p.z + 1.6f) / 5.2f);
            return e <= 1.0f ? static_cast<int>(p.z < -4.4f ? ice : p.y < 10.0f + p.z * 0.16f ? blue : white) : 0;
        });
    }
    b.part(Role::HEAD, {0, 12, 3.4f});
    tube(b, {{0, 11.4f, 3.0f}, {0, 13.6f, 5.4f}, {0, 16.4f, 5.0f}, {0, 18.6f, 3.6f}, {0, 20.6f, 4.4f}}, 1.7f, 1.2f, white);
    b.ellipsoid({0, 21.4f, 4.8f}, {2.2f, 2.0f, 2.4f}, white).limb({0, 21.0f, 6.6f}, {0, 20.2f, 11.4f}, 0.8f, 0.35f, beak);
    b.paint({-3, 22.2f, 2}, {3, 24, 7}, [&](Vec3 p, Mat m) { return m == white && std::fabs(p.x) < 1.2f ? static_cast<int>(red) : 0; });
    b.paint({-3, 20.8f, 5}, {3, 22.2f, 6.6f}, [&](Vec3 p, Mat m) { return m == white && std::fabs(p.x) > 1.3f ? static_cast<int>(ink) : 0; });
    tube(b, {{0, 22.6f, 3.6f}, {0, 23.6f, 0.8f}, {0, 22.4f, -2.4f}}, 0.7f, 0.35f, ice); // 冠羽
    b.fill({-3, 11, 2}, {3, 14, 7}, [&](Vec3 p) { return ellipse(p, {0, 12.2f, 4.6f}, {2.4f, 1.4f, 1.8f}) <= 1.0f && cellHash(p, 2) % 3 != 0 ? static_cast<int>(blue) : 0; });
    return b.build();
}

/// @brief 鈴猫。三毛で、胸と尾に大きな鈴
ModelPtr makeBellCat()
{
    const Mat white = modelMat(0xFBF4E6), orange = modelMat(0xE89A48), black = modelMat(0x3A3440), pink = modelMat(0xF2A0A0), ink = modelMat(0x14161F), eye = modelMat(0xB8E05A, 1.2f);
    const Mat gold = modelMat(0xF2C24A, 0.5f, 0.95f), cord = modelMat(0xD8433A);
    const auto coat = [&](const Vec3& p) {
        const float n = valueNoise(p.x * 0.34f + 20, p.y * 0.34f + 20, p.z * 0.34f + 20, 21);
        return n > 0.62f ? black : n > 0.50f ? orange : white;
    };
    ModelBuilder b("bellcat");
    beastBody(b, {white, white, white, ink}, 5.0f, 3.1f, 3.8f);
    b.paint({-5, 5, -7}, {5, 12, 7}, [&](Vec3 p, Mat m) { return m == white ? static_cast<int>(coat(p)) : 0; });
    b.part(Role::HEAD, {0, 8.4f, 3.6f}).fill({-6, 6, 0}, {6, 19, 10}, [&](Vec3 p) {
        const float ax = std::fabs(p.x);
        if (ellipse(p, {0, 11.4f, 5.0f}, {4.3f, 3.6f, 3.6f}) <= 1.0f)
        {
            return static_cast<int>(p.y < 10.8f && p.z > 5.4f ? white : coat(p));
        }
        const float t = (p.y - 13.4f) / 3.8f; // とがった耳
        if (t >= 0.0f && t <= 1.0f && std::fabs(ax - 2.9f) < 1.7f * (1.0f - t) && std::fabs(p.z - 4.6f) < 1.0f)
        {
            return static_cast<int>(p.z > 5.0f && std::fabs(ax - 2.9f) < 0.8f * (1.0f - t) ? pink : p.x > 0 ? orange : black);
        }
        return 0;
    });
    eyes(b, 1.9f, 11.8f, 6.0f, 1.0f, 1.2f, eye);
    b.paint({-4, 10.4f, 6}, {4, 13.2f, 10}, [&](Vec3 p, Mat m) { return m == eye && std::fabs(std::fabs(p.x) - 1.9f) < 0.4f ? static_cast<int>(ink) : 0; });
    b.box({-0.6f, 10.2f, 7.8f}, {0.6f, 10.9f, 9.0f}, pink);
    for (const float s : {-1.0f, 1.0f})
    {
        b.limb({2.4f * s, 10.4f, 7.6f}, {5.6f * s, 10.9f, 7.2f}, 0.25f, 0.25f, ink).limb({2.4f * s, 9.8f, 7.6f}, {5.4f * s, 9.3f, 7.2f}, 0.25f, 0.25f, ink);
    }
    b.fill({-4, 6.4f, 1.6f}, {4, 8.8f, 7.6f}, [&](Vec3 p) { // 組みひもの首輪
        const float d = std::sqrt(sq(p.x) + sq(p.z - 4.2f));
        return std::fabs(d - 2.9f) < 0.7f && std::fabs(p.y - 7.8f - (4.2f - p.z) * 0.18f) < 0.6f ? static_cast<int>(cord) : 0;
    });
    const auto bell = [&](const Vec3& c, float r) {
        b.fill(c - Vec3(r, r, r), c + Vec3(r, r, r), [&](Vec3 p) {
            if (length(p - c) > r) { return 0; }
            return static_cast<int>(p.y < c.y - r * 0.15f && std::fabs(p.x - c.x) < 0.35f && p.z > c.z ? ink : std::fabs(p.y - c.y) < 0.3f ? cord : gold);
        });
    };
    bell({0, 5.9f, 7.2f}, 1.9f);
    b.part(Role::TAIL, {0, 7.4f, -4.6f});
    tube(b, {{0, 7.6f, -4.6f}, {0, 9.0f, -7.6f}, {0.4f, 12.6f, -9.0f}, {1.4f, 15.6f, -7.8f}}, 1.1f, 0.8f, orange);
    b.ellipsoid({1.6f, 16.2f, -7.2f}, {1.2f, 1.2f, 1.2f}, black);
    bell({1.7f, 14.2f, -6.0f}, 1.2f);
    return b.build();
}

/// @brief 坑夫もぐら。灯のついた兜と大きな爪
ModelPtr makeMoleMiner()
{
    const Mat fur = modelMat(0x6A5262), furLight = modelMat(0x8C7080), pink = modelMat(0xF2A8A0), claw = modelMat(0xE8DCC8, 0.0f, 0.5f), ink = modelMat(0x14161F);
    const Mat helm = modelMat(0xE0A030, 0.0f, 0.6f), helmDark = modelMat(0x9A6A20, 0.0f, 0.6f), lamp = modelMat(0xFFF0B8, 6.5f), wood = modelMat(0x8A5E38), iron = modelMat(0xA8B4C0, 0.0f, 0.8f), vest = modelMat(0x3E6A8A), shine = modelMat(0xFFFFFF, 0.8f);
    ModelBuilder b("moleminer");
    for (const float s : {-1.0f, 1.0f})
    {
        b.part(s < 0 ? Role::LEG_L : Role::LEG_R, {2.4f * s, 2.4f, 0}).box({2.4f * s - 1.5f, 0, -1.6f}, {2.4f * s + 1.5f, 2.6f, 3.0f}, pink);
    }
    b.part(Role::BODY, {0, 2, 0}).fill({-7, 1.4f, -6}, {7, 13, 6}, [&](Vec3 p) {
        const float e = ellipse(p, {0, 7.0f, 0}, {5.6f, 5.8f, 4.8f});
        if (e > 1.0f)
        {
            return 0;
        }
        const bool belly = p.z > 1.6f && sq(p.x / 3.0f) + sq((p.y - 6.4f) / 4.0f) < 1.0f;
        const bool cloth = p.y < 9.4f && p.y > 3.6f && !belly;
        return static_cast<int>(belly ? furLight : cloth ? vest : fur);
    });
    // 背負ったつるはし
    b.limb({-5.0f, 3.0f, -5.6f}, {4.6f, 15.0f, -5.6f}, 0.6f, 0.6f, wood);
    tube(b, {{0.4f, 17.4f, -5.6f}, {4.0f, 15.6f, -5.6f}, {7.4f, 11.0f, -5.6f}}, 0.9f, 0.5f, iron);
    b.part(Role::HEAD, {0, 10.4f, 0.6f}).ellipsoid({0, 12.6f, 1.2f}, {4.2f, 3.6f, 4.0f}, fur).ellipsoid({0, 11.4f, 4.8f}, {2.0f, 1.5f, 2.2f}, furLight).ellipsoid({0, 11.9f, 7.0f}, {1.1f, 0.9f, 0.9f}, pink);
    b.paint({-4, 11.8f, 3}, {4, 13.4f, 7}, [&](Vec3 p, Mat m) { return m != 0 && std::fabs(std::fabs(p.x) - 2.3f) < 0.8f && p.z > 3.0f ? static_cast<int>(p.y > 12.8f && std::fabs(p.x) < 2.3f ? shine : ink) : 0; });
    b.fill({-6, 13.6f, -5}, {6, 20, 7}, [&](Vec3 p) { // 兜
        const float d = std::sqrt(sq(p.x) + sq(p.z - 1.0f));
        if (p.y > 14.2f && p.y < 15.2f && d < 5.4f && (d > 3.4f || p.y > 14.6f))
        {
            return static_cast<int>(helmDark);
        }
        return p.y >= 15.2f && ellipse(p, {0, 14.8f, 1.0f}, {4.5f, 3.8f, 4.4f}) <= 1.0f ? static_cast<int>(std::fabs(p.x) < 0.6f ? helmDark : helm) : 0;
    });
    b.ellipsoid({0, 16.6f, 5.2f}, {1.8f, 1.8f, 0.9f}, helmDark).ellipsoid({0, 16.6f, 5.8f}, {1.3f, 1.3f, 0.8f}, lamp);
    for (const float s : {-1.0f, 1.0f})
    {
        b.part(s < 0 ? Role::ARM_L : Role::ARM_R, {4.8f * s, 8.6f, 0.8f}).limb({4.6f * s, 8.6f, 0.6f}, {6.6f * s, 6.4f, 2.6f}, 1.8f, 1.8f, fur).ellipsoid({6.8f * s, 6.0f, 3.2f}, {1.9f, 1.9f, 1.4f}, pink);
        for (int k = -1; k <= 1; ++k)
        {
            b.limb({(6.8f + k * 1.2f) * s, 5.4f, 3.8f}, {(6.8f + k * 1.6f) * s, 3.4f, 6.2f}, 0.6f, 0.3f, claw);
        }
    }
    return b.build();
}

/// @brief 急須やどかり。注ぎ口から湯気が立つ
ModelPtr makeTeapotCrab()
{
    const Mat pot = modelMat(0xB0523C, 0.0f, 0.75f), potDark = modelMat(0x7E3428, 0.0f, 0.75f), glaze = modelMat(0xE8C08A, 0.0f, 0.75f), leaf = modelMat(0x5E8A4A);
    const Mat shell = modelMat(0xF08A62, 0.0f, 0.3f), pale = modelMat(0xFFD2B4), ink = modelMat(0x14161F), shine = modelMat(0xFFFFFF, 0.8f), steam = modelMat(0xEAF4FF, 0.5f), tea = modelMat(0xD8E07A, 1.6f);
    ModelBuilder b("teapotcrab");
    int i = 0;
    for (const float s : {-1.0f, 1.0f})
    {
        for (const float z : {-0.6f, 1.8f, 4.0f}) // 歩く脚
        {
            b.part(s < 0 ? Role::LEG_L : Role::LEG_R, {3.0f * s, 3.4f, z}, i++ * 1.9f);
            tube(b, {{2.6f * s, 3.4f, z}, {6.0f * s, 4.6f, z + 0.4f}, {7.4f * s, 0.4f, z + 0.8f}}, 0.9f, 0.45f, shell);
        }
        b.part(s < 0 ? Role::ARM_L : Role::ARM_R, {3.0f * s, 4.6f, 5.2f}); // はさみ
        const float big = s > 0 ? 1.25f : 0.9f;
        b.limb({2.8f * s, 4.4f, 5.0f}, {5.4f * s, 5.0f, 7.4f}, 1.0f, 1.0f, shell);
        b.fill({5.6f * s - 3.2f, 2.6f, 6.6f}, {5.6f * s + 3.2f, 8.6f, 12.6f}, [&](Vec3 p) {
            const Vec3 c(5.8f * s, 5.4f, 9.0f);
            const float e = ellipse(p, c, {1.9f * big, 1.6f * big, 2.6f * big});
            const bool gap = p.z > 9.4f && std::fabs(p.y - 5.4f) < (p.z - 9.4f) * 0.42f;
            return e <= 1.0f && !gap ? static_cast<int>(p.z > 10.4f ? pale : shell) : 0;
        });
    }
    b.part(Role::HEAD, {0, 4, 4}).ellipsoid({0, 5.0f, 4.6f}, {2.8f, 2.2f, 2.6f}, shell);
    for (const float s : {-1.0f, 1.0f})
    {
        b.limb({1.1f * s, 6.4f, 5.8f}, {1.6f * s, 9.4f, 7.0f}, 0.5f, 0.5f, shell).ellipsoid({1.6f * s, 10.2f, 7.2f}, {1.2f, 1.2f, 1.2f}, ink);
        b.box({1.6f * s - 0.5f, 10.4f, 8.0f}, {1.6f * s + 0.2f, 11.0f, 8.6f}, shine);
    }
    // 急須
    b.part(Role::BODY, {0, 4, -1}).fill({-8, 3, -9}, {8, 18, 6}, [&](Vec3 p) {
        const Vec3 c(0, 9.4f, -1.8f);
        const float e = ellipse(p, c, {6.0f, 5.0f, 5.6f});
        if (e <= 1.0f)
        {
            if (p.z > 1.8f && p.y < 6.6f) { return 0; } // 顔を出す穴
            const float band = std::fabs(p.y - 10.4f);
            const float a = std::atan2(p.x, p.z + 1.8f);
            if (band < 1.3f)
            {
                return static_cast<int>(std::fabs(std::sin(a * 4.0f)) > band * 0.8f + 0.2f ? leaf : glaze);
            }
            return static_cast<int>(p.y < 6.4f ? potDark : pot);
        }
        const float d = std::sqrt(sq(p.x) + sq(p.z + 1.8f)); // ふた
        if (p.y > 13.4f && p.y < 14.8f && d < 3.6f) { return static_cast<int>(potDark); }
        return length(p - Vec3(0, 15.6f, -1.8f)) < 1.2f ? static_cast<int>(glaze) : 0;
    });
    tube(b, {{4.8f, 8.0f, -1.8f}, {7.4f, 10.4f, -1.8f}, {8.6f, 13.4f, -1.8f}}, 1.6f, 0.9f, pot); // 注ぎ口
    b.ellipsoid({8.7f, 13.9f, -1.8f}, {0.8f, 0.5f, 0.8f}, tea);
    tube(b, {{-5.0f, 12.0f, -1.8f}, {-8.0f, 12.2f, -1.8f}, {-8.6f, 8.6f, -1.8f}, {-5.6f, 6.8f, -1.8f}}, 0.8f, 0.8f, potDark); // 取っ手
    b.part(Role::TENTACLE, {8.8f, 14.6f, -1.8f}, 0.5f);
    b.ellipsoid({8.9f, 16.0f, -1.8f}, {0.9f, 0.9f, 0.9f}, steam).ellipsoid({8.4f, 18.4f, -1.8f}, {1.3f, 1.1f, 1.2f}, steam).ellipsoid({9.2f, 21.0f, -1.8f}, {0.9f, 0.8f, 0.8f}, steam);
    return b.build();
}

/// @brief 星いもり。背中に夜空が広がっている
ModelPtr makeStarNewt()
{
    const Mat night = modelMat(0x22306E, 0.0f, 0.5f), deep = modelMat(0x161E4A, 0.0f, 0.5f), belly = modelMat(0xF2B05A), star = modelMat(0xFFF2B0, 5.0f), blueStar = modelMat(0x9FD0FF, 3.2f);
    const Mat gill = modelMat(0xE86AA8, 0.8f), ink = modelMat(0x14161F), shine = modelMat(0xFFFFFF, 0.8f), glow = modelMat(0xFFD23A, 4.5f);
    const auto sky = [&](const Vec3& p) {
        const int h = cellHash(p, 77) % 46;
        return h == 0 ? star : h == 1 ? blueStar : valueNoise(p.x * 0.4f + 9, p.y * 0.4f + 9, p.z * 0.4f + 9, 6) > 0.55f ? deep : night;
    };
    ModelBuilder b("starnewt");
    int i = 0;
    for (const float z : {3.4f, -3.2f})
    {
        for (const float s : {-1.0f, 1.0f})
        {
            b.part(s < 0 ? Role::LEG_L : Role::LEG_R, {2.8f * s, 3.6f, z}, (i++ % 3 == 0 ? 0.0f : PI_F));
            tube(b, {{2.6f * s, 3.6f, z}, {5.2f * s, 3.4f, z + 0.6f}, {5.8f * s, 0.8f, z + 1.4f}}, 1.1f, 0.9f, night);
            b.box({5.8f * s - 1.4f, 0, z + 0.4f}, {5.8f * s + 1.4f, 0.9f, z + 3.4f}, belly);
        }
    }
    b.part(Role::BODY, {0, 3, 0}).fill({-5, 1.6f, -7}, {5, 9, 6}, [&](Vec3 p) {
        return ellipse(p, {0, 4.8f, -0.4f}, {3.7f, 3.0f, 6.0f}) <= 1.0f ? static_cast<int>(p.y < 3.4f ? belly : sky(p)) : 0;
    });
    b.fill({-0.8f, 7, -6}, {0.8f, 10, 4}, [&](Vec3 p) { return p.y < 7.8f + 1.3f * std::fabs(std::sin(p.z * 0.9f)) ? static_cast<int>(gill) : 0; }); // 背びれ
    b.part(Role::HEAD, {0, 5, 4.6f}).fill({-6, 3, 3}, {6, 12, 13}, [&](Vec3 p) {
        return ellipse(p, {0, 7.0f, 7.6f}, {4.6f, 3.0f, 4.0f}) <= 1.0f ? static_cast<int>(p.y < 5.8f ? belly : sky(p)) : 0;
    });
    for (const float s : {-1.0f, 1.0f})
    {
        b.ellipsoid({3.0f * s, 9.4f, 8.6f}, {1.5f, 1.6f, 1.5f}, ink).box({3.0f * s - 0.6f, 9.8f, 9.6f}, {3.0f * s + 0.2f, 10.6f, 10.2f}, shine);
        for (int k = 0; k < 3; ++k) // 外えら
        {
            tube(b, {{4.0f * s, 7.4f, 5.6f}, {(6.0f + k * 0.3f) * s, 7.0f + k * 1.9f, 4.4f - k * 0.4f}, {(7.6f - k * 0.4f) * s, 7.4f + k * 2.9f, 3.4f}}, 0.6f, 0.35f, gill);
        }
    }
    b.part(Role::TAIL, {0, 5, -5.6f}).fill({-3, 2, -18}, {3, 14, -4.4f}, [&](Vec3 p) {
        for (float t = 0.0f; t <= 1.0f; t += 0.05f)
        {
            const Vec3 c(std::sin(t * 3.4f) * 1.2f, 4.8f + t * t * 5.6f, -5.0f - t * 9.6f);
            if (sq((p.x - c.x) / (1.9f - t * 1.2f)) + sq((p.y - c.y) / (2.4f - t * 0.9f)) + sq((p.z - c.z) / 1.0f) < 1.0f)
            {
                return static_cast<int>(p.y < c.y - 1.2f ? belly : sky(p));
            }
        }
        return 0;
    });
    b.fill({-5, 7, -17.4f}, {4, 16, -14.6f}, [&](Vec3 p) { // しっぽの先の一番星
        const float x = p.x + 0.3f, y = p.y - 11.4f, d = std::sqrt(x * x + y * y);
        const float seg = std::fabs(std::remainder(std::atan2(x, y), 2.0f * PI_F / 5.0f)) / (PI_F / 5.0f);
        return d < lerp(3.7f, 1.6f, seg) && std::fabs(p.z + 16.0f) < 0.9f ? static_cast<int>(glow) : 0;
    });
    return b.build();
}
} // namespace

namespace creature
{
std::vector<ModelPtr> makeCompanions()
{
    const PalettePage page(1);
    return {makeStoneLantern(), makeLampMoth(), makeSnowHeron(), makeBellCat(), makeMoleMiner(), makeTeapotCrab(), makeStarNewt()};
}
} // namespace creature
