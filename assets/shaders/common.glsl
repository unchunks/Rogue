// 全パス共通: ボクセル格子の参照・レイトレース・光源
uniform usampler3D uVox;      // 素材番号 (x, z, y)
uniform usampler3D uCoarse;   // 4x4x4 ごとの占有（空間スキップ用）
uniform sampler3D uAlb;       // 4x4x4 ごとの平均色 + 充填率
uniform sampler3D uGI;        // 間接光ボリューム
uniform sampler2D uPal;       // 256x8 パレット（2行で1ページ）
uniform usampler2D uTileLights;
uniform vec3 uGrid;           // 格子の大きさ (x, y, z)
uniform float uTime;
uniform int uDynLights;       // 先頭から何個が動く光源か
uniform vec3 uSunDir;
uniform vec3 uSunCol;
uniform vec3 uSkyTop;
uniform vec3 uSkyBottom;
uniform vec3 uAmbient;

layout(std140) uniform Lights
{
    vec4 uL[512];             // [2i] = 位置・半径, [2i+1] = 色・柔らかさ
};

const vec3 NORMALS[6] = vec3[6](vec3(1,0,0), vec3(-1,0,0), vec3(0,1,0), vec3(0,-1,0), vec3(0,0,1), vec3(0,0,-1));

float hash13(vec3 p)
{
    p = fract(p * 0.1031);
    p += dot(p, p.zyx + 31.32);
    return fract((p.x + p.y) * p.z);
}
vec3 hash33(vec3 p)
{
    p = fract(p * vec3(0.1031, 0.1030, 0.0973));
    p += dot(p, p.yxz + 33.33);
    return fract((p.xxy + p.yxx) * p.zyx);
}
float vnoise(vec3 p)
{
    vec3 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float a = mix(mix(hash13(i), hash13(i + vec3(1,0,0)), f.x), mix(hash13(i + vec3(0,1,0)), hash13(i + vec3(1,1,0)), f.x), f.y);
    float b = mix(mix(hash13(i + vec3(0,0,1)), hash13(i + vec3(1,0,1)), f.x), mix(hash13(i + vec3(0,1,1)), hash13(i + vec3(1,1,1)), f.x), f.y);
    return mix(a, b, f.z);
}

uint voxAt(ivec3 c) { return texelFetch(uVox, c.xzy, 0).r; }
bool solidAt(ivec3 c)
{
    if (any(lessThan(c, ivec3(0))) || any(greaterThanEqual(c, ivec3(uGrid)))) return false;
    uint m = voxAt(c);
    return m != 0u && m < 128u;
}
vec3 gridUV(vec3 p) { return (p / uGrid).xzy; }

struct Hit { bool hit; float t; ivec3 cell; vec3 n; uint mat; };

// 2段階DDA。空の4^3ブロックは一気に飛ばす。skipDyn: この距離までは動く物体のボクセルを無視（自己影の防止）
Hit trace(vec3 ro, vec3 rd, float tmax, float skipDyn, int steps)
{
    Hit h;
    h.hit = false; h.t = tmax; h.mat = 0u; h.n = vec3(0.0); h.cell = ivec3(0);
    rd = mix(rd, vec3(1e-5), lessThan(abs(rd), vec3(1e-5)));
    vec3 inv = 1.0 / rd;
    vec3 fwd = step(vec3(0.0), rd);
    // 格子の外から始まる場合は境界まで進める
    vec3 ta = (vec3(0.0) - ro) * inv, tb = (uGrid - ro) * inv;
    vec3 tn = min(ta, tb), tf = max(ta, tb);
    float t = max(max(tn.x, max(tn.y, tn.z)), 0.0);
    float tend = min(tmax, min(tf.x, min(tf.y, tf.z)));
    vec3 side = step(tn.yzx, tn.xyz) * step(tn.zxy, tn.xyz);
    for (int i = 0; i < steps; ++i)
    {
        if (t >= tend) return h;
        vec3 p = ro + rd * (t + 0.0015);
        ivec3 c = ivec3(floor(p));
        ivec3 cc = c >> 2;
        vec3 b;
        if (texelFetch(uCoarse, cc.xzy, 0).r == 0u)
        {
            b = (vec3(cc) + fwd) * 4.0;
        }
        else
        {
            uint m = voxAt(c);
            if (m != 0u && m < 250u && !(m >= 128u && t < skipDyn))
            {
                h.hit = true; h.t = t; h.cell = c; h.mat = m;
                h.n = -side * sign(rd);
                return h;
            }
            b = vec3(c) + fwd;
        }
        vec3 tt = (b - ro) * inv;
        t = min(tt.x, min(tt.y, tt.z));
        side = step(tt.xyz, tt.yzx) * step(tt.xyz, tt.zxy);
    }
    return h;
}

float visible(vec3 ro, vec3 rd, float tmax, float skipDyn)
{
    return trace(ro, rd, tmax, skipDyn, 72).hit ? 0.0 : 1.0;
}
// 粗い格子だけを使う速い遮蔽判定（間接光・霧用）
float visibleCoarse(vec3 ro, vec3 rd, float tmax)
{
    float occ = 0.0;
    float stepLen = 4.0;
    for (float t = 3.0; t < tmax; t += stepLen)
    {
        vec3 p = ro + rd * t;
        if (any(lessThan(p, vec3(0.0))) || any(greaterThanEqual(p, uGrid))) break;
        occ += textureLod(uAlb, gridUV(p), 0.0).a;
        if (occ > 1.4) return 0.0;
        stepLen = min(stepLen * 1.12, 9.0);
    }
    return clamp(1.0 - occ * 0.72, 0.0, 1.0);
}

float attenuation(float d, float radius)
{
    float k = clamp(1.0 - pow(d / radius, 4.0), 0.0, 1.0);
    return k * k / (1.0 + d * d * 0.0055);
}

int lightCount() { return uDynLights + 8; }
// i番目の候補光源を返す。前半は動く光源、後半は足元タイルに登録された固定光源
bool fetchLight(int i, vec3 p, out vec4 posR, out vec4 col)
{
    int id = i;
    if (i >= uDynLights)
    {
        ivec2 tile = ivec2(floor(p.xz / 16.0));
        ivec2 size = textureSize(uTileLights, 0);
        if (any(lessThan(tile, ivec2(0))) || tile.x * 8 >= size.x || tile.y >= size.y) return false;
        uint v = texelFetch(uTileLights, ivec2(tile.x * 8 + (i - uDynLights), tile.y), 0).r;
        if (v == 255u) return false;
        id = int(v);
    }
    posR = uL[id * 2];
    col = uL[id * 2 + 1];
    return true;
}

vec3 sampleGI(vec3 p)
{
    vec3 uv = gridUV(p);
    vec3 inside = step(vec3(0.0), uv) * step(uv, vec3(1.0));
    float k = inside.x * inside.y * inside.z;
    return mix(uAmbient, textureLod(uGI, clamp(uv, 0.0, 1.0), 0.0).rgb, k);
}

vec3 palColor(uint m) { return texelFetch(uPal, ivec2(int(m), 0), 0).rgb; }
