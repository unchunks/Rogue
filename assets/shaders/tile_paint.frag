// 2D表示のタイル その3: 明るさをそろえ、歩けない所を沈め、素材や段差の境目に線を入れて画素にする
uniform sampler2D uLit;
uniform sampler2D uGlow;
uniform usampler2D uSeen;
uniform usampler2D uCell;
uniform sampler2D uPal;
uniform sampler2D uMean;
uniform int uMeanLevel;
uniform float uExposure;        // 3D表示の露出
uniform float uFloorLight;      // 床の明るさの平均の目安
uniform float uRawLight;        // 調整する前の床の明るさの、10の土地での中ほど
uniform vec3 uTint;
layout(location = 0) out vec4 oColor;

const uint TOP = 1u, FRONT = 2u, WATER = 3u;
const ivec2 SIZE = ivec2(SPAN, SPAN * 2);

float luma(vec3 c) { return dot(c, vec3(0.2126, 0.7152, 0.0722)); }
bool walk(int x, int z)
{
    return x >= 0 && z >= 0 && x < SPAN && z < SPAN && texelFetch(uCell, ivec2(x, z) / TILE, 0).r >= CELL_FLOOR;
}

// 歩ける床からの距離
float away(ivec2 c)
{
    ivec2 tile = c / TILE;
    float best = 1e6;
    for (int dy = -3; dy <= 3; ++dy)
    {
        for (int dx = -3; dx <= 3; ++dx)
        {
            ivec2 t = tile + ivec2(dx, dy);
            if (!walk(t.x * TILE, t.y * TILE)) continue;
            ivec2 lo = t * TILE, hi = lo + TILE - 1;
            vec2 d = vec2(max(max(lo - c, c - hi), ivec2(0)));
            // 縦横と斜め45度の歩数で測った長さ
            best = min(best, max(d.x, d.y) + 0.41 * min(d.x, d.y));
        }
    }
    return best;
}

bool inPicture(ivec2 c) { return all(greaterThanEqual(c, ivec2(0))) && all(lessThan(c, SIZE)); }

// となりの点が、同じ素材でひと続きの面か
bool joined(ivec2 at, uvec4 a, ivec2 step)
{
    ivec2 n = at + step;
    if (!inPicture(n)) return true;
    uvec4 b = texelFetch(uSeen, n, 0);
    if (a.z != b.z) return false;
    if (a.z == 0u || a.z == WATER) return true;
    if (a.z == TOP ? a.y != b.y : a.x != b.x) return false;
    // 草や雪の細かい色むらには、線を引かない
    vec3 d = abs(texelFetch(uPal, ivec2(int(a.w), 2), 0).rgb - texelFetch(uPal, ivec2(int(b.w), 2), 0).rgb);
    return max(d.x, max(d.y, d.z)) < 0.13;
}

bool floorAt(ivec2 at)
{
    if (!inPicture(at)) return false;
    uvec4 s = texelFetch(uSeen, at, 0);
    return s.z == TOP && walk(at.x, int(s.x));
}

vec3 curve(vec3 v) { return v * (2.51 * v + 0.03) / (v * (2.43 * v + 0.59) + 0.14); }
// 3D表示の仕上げ（post.frag）と同じ、彩度を保ちながら白へ抜ける色調
vec3 tonemap(vec3 c)
{
    float peak = max(c.x, max(c.y, c.z));
    return mix(curve(c), c * (curve(vec3(peak)).x / max(peak, 1e-4)), 0.45);
}

void main()
{
    ivec2 px = ivec2(gl_FragCoord.xy);
    ivec2 at = px / ivec2(VOXEL_PX, VOXEL_PX / 2), in4 = px % ivec2(VOXEL_PX, VOXEL_PX / 2);
    uvec4 s = texelFetch(uSeen, at, 0);

    // どの土地でも見やすい明るさへ寄せつつ、昼の森は明るく、炉心や夜の底は暗く残す
    vec2 mean = texelFetch(uMean, ivec2(0), uMeanLevel).rg;
    float middle = mean.y > 0.0 ? mean.x / mean.y : 0.3;
    float raw = max(0.0004, middle * middle), target = uFloorLight * pow(raw * uExposure / uRawLight, 0.3);

    vec3 c = texelFetch(uLit, at, 0).rgb * (target / raw), glow = texelFetch(uGlow, at, 0).rgb;
    float l = luma(c);
    c = mix(c, vec3(l), 0.05);
    if (l > target) c *= pow(target / l, 0.55); // 灯りのそばだけが飛ばないよう、明るい所をなだらかにする
    if (!walk(at.x, int(s.x)))
    {
        // 床から離れるほど暗くして、歩ける所を目立たせる
        float keep = mix(1.0, 0.22, smoothstep(2.0, 44.0, away(ivec2(at.x, int(s.x))))) * (s.z == FRONT ? 0.85 : 0.52);
        c *= keep;
        glow *= 0.35 + 0.65 * keep;
        if (floorAt(at + ivec2(1, 0)) || floorAt(at - ivec2(1, 0)) || floorAt(at + ivec2(0, 1)) || floorAt(at - ivec2(0, 1)))
        {
            c *= 0.30;
            glow *= 0.30;
        }
    }
    c += glow;

    // 石や段差の境目に線を入れる。左上からの光で、左と上を明るく、右と下を暗くする
    bool onRight = in4.x == VOXEL_PX - 1, onDown = in4.y == VOXEL_PX / 2 - 1;
    bool lastRow = s.z != TOP || at.y + 1 >= SIZE.y || texelFetch(uSeen, at + ivec2(0, 1), 0).x != s.x;
    float tone = onRight || (onDown && lastRow) ? 0.94 : 1.0;
    if ((in4.x == 0 && !joined(at, s, ivec2(-1, 0))) || (in4.y == 0 && !joined(at, s, ivec2(0, -1)))) tone = 1.22;
    if ((onRight && !joined(at, s, ivec2(1, 0))) || (onDown && !joined(at, s, ivec2(0, 1)))) tone = 0.68;

    // 32段階に丸めて、ドット絵の色数に寄せる
    vec3 v = floor(clamp(tonemap(c * tone * uTint), 0.0, 1.0) * 8191.0) / 8191.0;
    oColor = vec4(floor(floor(pow(v, vec3(1.0 / 2.2)) * 31.0 + 0.5) * 255.0 / 31.0 + 0.01) / 255.0, 1.0);
}
