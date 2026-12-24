// 2D表示のタイル その1: 地形を斜め上から見下ろし、点ごとに見えている面を探して照らす。
// 見た目の決まりは src/Render3D/TileBaker.cpp（OpenGLが使えない環境用）と同じ。片方を変えたら、もう片方も合わせる
uniform usampler3D uVox;        // 素材番号 (x, z, y)
uniform usampler2D uWater;      // 水面のある列
uniform usampler2D uCell;       // マスの種類
uniform usampler2D uNear;       // マスごとの、届く灯り（番号 + 1、0で終わり）
uniform sampler2D uLightData;   // 1列目 = 位置・半径, 2列目 = 色
uniform sampler2D uPal;         // 1行目 = 色・発光, 2行目 = 色むら・種類・反射, 3行目 = 見た目の色
uniform int uNearMax;
uniform int uHeight;
uniform int uWaterY;
uniform uint uSeed;
uniform vec3 uFloorColor;
uniform vec3 uSunDir;
uniform vec3 uSunColor;
uniform vec3 uAmbient;
uniform vec3 uSkyTop;
uniform vec3 uWaterTint;

layout(location = 0) out vec4 oLit;     // 照らされて見える色
layout(location = 1) out vec4 oGlow;    // 自分で光っている色
layout(location = 2) out uvec4 oSeen;   // 見えている面: 奥行き・高さ・向き・素材

const uint TOP = 1u, FRONT = 2u, WATER = 3u;
const int LAVA = 1, CRYSTAL = 2, PORTAL = 3, RUNE = 5;
const ivec2 AROUND[4] = ivec2[4](ivec2(1, 0), ivec2(-1, 0), ivec2(0, 1), ivec2(0, -1));

struct Lit { vec3 color; vec3 glow; };
struct Mat { vec3 color; float emissive; float grain; int kind; float reflect; };

uint hashU(uint x)
{
    x ^= x >> 16u; x *= 0x7feb352du; x ^= x >> 15u; x *= 0x846ca68bu; x ^= x >> 16u;
    return x;
}
float rand01(ivec3 p, uint seed)
{
    uint h = hashU(uint(p.x) * 73856093u ^ hashU(uint(p.y) * 19349663u ^ hashU(uint(p.z) * 83492791u ^ seed)));
    return float(h & 0xFFFFFFu) / 16777216.0;
}
float valueNoise(vec3 p, uint seed)
{
    ivec3 i = ivec3(floor(p));
    vec3 f = p - vec3(i);
    f = f * f * (3.0 - 2.0 * f);
    float a = mix(mix(rand01(i, seed), rand01(i + ivec3(1, 0, 0), seed), f.x), mix(rand01(i + ivec3(0, 1, 0), seed), rand01(i + ivec3(1, 1, 0), seed), f.x), f.y);
    float b = mix(mix(rand01(i + ivec3(0, 0, 1), seed), rand01(i + ivec3(1, 0, 1), seed), f.x), mix(rand01(i + ivec3(0, 1, 1), seed), rand01(i + ivec3(1, 1, 1), seed), f.x), f.y);
    return mix(a, b, f.z);
}

bool inside(ivec2 c) { return all(greaterThanEqual(c, ivec2(0))) && all(lessThan(c, ivec2(SPAN))); }
uint voxel(int x, int y, int z)
{
    return inside(ivec2(x, z)) && y >= 0 && y < uHeight ? texelFetch(uVox, ivec3(x, z, y), 0).r : 0u;
}
bool solid(int x, int y, int z) { return voxel(x, y, z) != 0u; }
uint cellAt(ivec2 c) { return inside(c) ? texelFetch(uCell, c / TILE, 0).r : 0u; }
bool walk(int x, int z) { return cellAt(ivec2(x, z)) >= CELL_FLOOR; }
bool stairs(int x, int z) { return cellAt(ivec2(x, z)) == CELL_STEP; }

Mat material(uint id)
{
    vec4 a = texelFetch(uPal, ivec2(int(id), 0), 0), b = texelFetch(uPal, ivec2(int(id), 1), 0);
    return Mat(a.rgb, a.a, b.x, int(b.y), b.z);
}

bool blocked(vec3 p, vec3 stride, int count)
{
    for (int i = 0; i < count; ++i)
    {
        p += stride;
        ivec3 c = ivec3(p);
        if (p.x < 0.0 || p.z < 0.0 || c.x >= SPAN || c.z >= SPAN || c.y >= uHeight) return false;
        uint m = texelFetch(uVox, c.xzy, 0).r;
        if (m != 0u && m < 250u) return true;
    }
    return false;
}

// 面に届く光の量
vec3 lightAt(vec3 p, vec3 n, float occlusion)
{
    vec3 sum = (uAmbient + uSkyTop * 0.10) * ((0.72 + 0.28 * n.y) * occlusion);
    ivec2 c = ivec2(p.xz);
    bool steps = stairs(c.x, c.y); // 段が影や光に埋もれないよう、そろった明るさにする
    float facing = dot(n, uSunDir);
    if (facing > 0.0)
    {
        // 歩く床に落ちる影は薄くする。濃いと、歩けない所と見分けにくい
        float shadow = n.y > 0.5 && p.y < float(GROUND) + 1.0 && walk(c.x, c.y) ? 0.5 : 0.0;
        sum += uSunColor * (facing * (steps || !blocked(p, uSunDir, 70) ? 1.0 : shadow));
    }
    sum += uSunColor * (0.12 * occlusion); // まわりからの照り返し
    ivec2 tile = clamp(c / TILE, ivec2(0), ivec2(SPAN / TILE - 1));
    for (int i = 0; i < uNearMax; ++i)
    {
        uint id = texelFetch(uNear, ivec2(tile.x * uNearMax + i, tile.y), 0).r;
        if (id == 0u) break;
        vec4 at = texelFetch(uLightData, ivec2(0, int(id) - 1), 0);
        vec3 to = at.xyz - p;
        float d = length(to);
        if (d >= at.w || (steps && d < float(TILE) * 0.8)) continue;
        float near2 = d * d / (at.w * at.w), k = clamp(1.0 - near2 * near2, 0.0, 1.0), fade = k * k / (1.0 + d * d * 0.0055);
        float direct = max(0.0, dot(n, to) / max(d, 0.001));
        bool hidden = blocked(p, to * (2.0 / max(d, 2.0)), int(d * 0.5) - 2);
        sum += texelFetch(uLightData, ivec2(1, int(id) - 1), 0).rgb * (fade * ((hidden ? 0.0 : direct) + 0.14 * occlusion));
    }
    return sum;
}

// 水面の波の筋にあたるか
bool ripple(int x, int z)
{
    float wave = valueNoise(vec3(float(x) * 0.13, 1.0, float(z) * 0.30), uSeed + 71u) * 0.6 + valueNoise(vec3(float(x) * 0.31, 2.0, float(z) * 0.62), uSeed + 72u) * 0.4;
    return abs(wave - 0.5) < 0.028;
}

Lit shadeVoxel(int x, int y, int z, bool top)
{
    Mat m = material(voxel(x, y, z));
    float r = rand01(ivec3(x, y, z), 91u);
    bool ground = top && y >= GROUND - 2 && y < GROUND && walk(x, z);
    vec3 color = (ground ? mix(m.color, uFloorColor, 0.18) : m.color) * (1.0 + (floor(r * 5.0) / 4.0 - 0.5) * 2.0 * m.grain * (ground ? 0.6 : 1.0));
    if (ground && m.reflect > 0.8)
    {
        // 水たまり
        color = mix(color, uWaterTint * 0.32, 0.75);
        if (ripple(x, z)) color *= 1.9;
    }

    // 出っぱった角を明るく、くぼみの縁を暗く
    ivec3 at = ivec3(x, y, z), u = ivec3(1, 0, 0), v = top ? ivec3(0, 0, 1) : ivec3(0, 1, 0), o = top ? ivec3(0, 1, 0) : ivec3(0, 0, 1);
    int convex = 0;
    float occ = 0.0;
    for (int i = 0; i < 4; ++i)
    {
        ivec3 a = u * AROUND[i].x + v * AROUND[i].y, p0 = at + a, p1 = p0 + o, p2 = p1 + a;
        convex += solid(p0.x, p0.y, p0.z) ? 0 : 1;
        occ += (solid(p1.x, p1.y, p1.z) ? 1.0 : 0.0) + (solid(p2.x, p2.y, p2.z) ? 0.55 : 0.0);
        ivec3 q = at + u * ((i & 1) == 0 ? 1 : -1) + v * (i < 2 ? 1 : -1) + o;
        occ += solid(q.x, q.y, q.z) ? 0.7 : 0.0;
    }
    color *= 1.0 + 0.13 * float(min(convex, 2));
    float open = 1.0 - 0.68 * clamp(occ / 5.6, 0.0, 1.0);
    if (top)
    {
        int walls = 0;
        for (int i = 0; i < 4; ++i)
        {
            ivec2 a = AROUND[i] * 5;
            walls += (solid(x + a.x, y + 5, z + a.y) ? 1 : 0) + (solid(x + a.x * 2, y + 5, z + a.y * 2) ? 1 : 0);
        }
        open *= 1.0 - 0.05 * float(walls);
    }

    float power = m.emissive;
    if (m.kind == LAVA)
    {
        // 冷えた殻と光る割れ目
        float n = valueNoise(vec3(float(x) * 0.085, 0.0, float(z) * 0.085), uSeed) * 0.65 + valueNoise(vec3(float(x) * 0.23, 3.0, float(z) * 0.23), uSeed) * 0.35;
        float k = floor(clamp(n * 1.5 - 0.22, 0.0, 1.0) * 6.0) / 6.0;
        const vec3 crust = vec3(0.10, 0.022, 0.012), hot = vec3(1.0, 0.26, 0.03), white = vec3(1.0, 0.72, 0.22);
        color = k < 0.5 ? mix(crust, hot, k * 2.0) : mix(hot, white, k * 2.0 - 1.0);
        power *= (0.12 + 1.15 * k * k) * 0.5;
    }
    else if (m.kind == CRYSTAL) power *= 0.5 + 0.4 * r;
    else if (m.kind == RUNE) power *= 0.55;
    else if (m.kind == PORTAL)
    {
        // 階段の奥の光。その土地の色で、下ほど明るい
        ivec2 tile = ivec2(x, z) / TILE;
        for (int i = 0; i < uNearMax; ++i)
        {
            uint id = texelFetch(uNear, ivec2(tile.x * uNearMax + i, tile.y), 0).r;
            if (id == 0u) break;
            if (ivec2(texelFetch(uLightData, ivec2(0, int(id) - 1), 0).xz) / TILE == tile)
            {
                vec3 l = texelFetch(uLightData, ivec2(1, int(id) - 1), 0).rgb;
                color = l * (1.0 / max(l.x, max(l.y, l.z)));
                break;
            }
        }
        power = mix(2.6, 0.15, clamp(float(y) / 8.0, 0.0, 1.0));
    }
    if (ground) power *= 0.35; // 上に立つものが見えるよう、光る目地は抑える
    if (y < GROUND - 1 && stairs(x, z)) open *= mix(0.05, 0.95, float(y) / float(GROUND)); // 下の段ほど暗く

    vec3 glow = color * (power * 0.55);
    if (top && !ground)
    {
        // 灯りの笠は、上から見ても光って見えるようにする
        for (int below = 1; below <= 3; ++below)
        {
            uint lamp = voxel(x, y - below, z);
            if (lamp == 0u) continue;
            Mat flame = material(lamp);
            if (flame.kind == 0 && flame.emissive > 1.0) { glow += flame.color * 0.55; break; }
        }
    }
    vec3 p = vec3(x, y, z) + (top ? vec3(0.5, 1.05, 0.5) : vec3(0.5, 0.5, 1.05));
    vec3 lit = m.kind == LAVA ? vec3(0.0) : color * lightAt(p, vec3(o), open);
    return Lit(lit, glow);
}

// 水底 under の上に、水の色と波を重ねる
Lit shadeWater(Lit under, int bed, int x, int y, int z)
{
    float depth = float(y - bed) * 1.4;
    vec3 clear = exp((uWaterTint - 1.0) * depth * 0.17);
    vec3 around = lightAt(vec3(x, y, z) + vec3(0.5, 1.0, 0.5), vec3(0.0, 1.0, 0.0), 1.0);
    vec3 color = under.color * clear + uWaterTint * around * (1.0 - clear) * 0.55 + uSkyTop * 0.05;

    // 波の筋と、岸の泡
    if (ripple(x, z)) color += (uWaterTint * 0.5 + 0.10) * around * 0.55;
    bool shore = false;
    for (int i = 0; i < 4; ++i) shore = shore || solid(x + AROUND[i].x, y, z + AROUND[i].y);
    if (shore && rand01(ivec3(x, 5, z), uSeed) > 0.35) color = mix(color, (around + 0.03) * vec3(0.85, 0.95, 1.0), 0.45);
    return Lit(color, under.glow * clear * 0.8);
}

void main()
{
    int x = int(gl_FragCoord.x), row = int(gl_FragCoord.y);
    oLit = vec4(0.0);
    oGlow = vec4(0.0);
    oSeen = uvec4(0u);
    // 手前で高い面から順に調べ、最初に当たったものが見える。高さ1つで半ボクセルぶん上にずれる
    int y = uHeight - 1, z = 0;
    uint face = 0u, m = 0u;
    for (; y >= 0; --y)
    {
        int slant = row + y + 1 - GROUND;
        if (slant < 0) break;
        z = slant / 2;
        m = voxel(x, y, z);
        if (m != 0u) face = solid(x, y + 1, z) ? 0u : TOP;
        else if (y == uWaterY && inside(ivec2(x, z)) && texelFetch(uWater, ivec2(x, z), 0).r != 0u) face = WATER;
        if (face == 0u && (slant & 1) == 0 && z >= 1)
        {
            --z;
            m = voxel(x, y, z);
            face = m != 0u && !solid(x, y, z + 1) ? FRONT : 0u;
        }
        if (face != 0u) break;
    }
    if (face == 0u) return;

    int bed = y;
    if (face == WATER)
    {
        --bed;
        while (bed > 0 && !solid(x, bed, z)) --bed;
    }
    Lit lit = Lit(vec3(0.0), vec3(0.0));
    if (solid(x, bed, z)) lit = shadeVoxel(x, bed, z, face != FRONT);
    if (face == WATER) lit = shadeWater(lit, bed, x, y, z);
    oLit = vec4(lit.color, 1.0);
    oGlow = vec4(lit.glow, 1.0);
    oSeen = uvec4(uint(z), uint(y), face, m);
}
