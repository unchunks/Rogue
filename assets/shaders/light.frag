in vec2 vUV;
uniform sampler2D uG0;
uniform sampler2D uG1;
uniform sampler2D uG2;
uniform sampler2D uG3;
uniform sampler2D uDepth;
uniform mat4 uInvVP;
uniform vec3 uEye;
uniform vec2 uRes;
uniform vec3 uFogColor;
uniform float uDistFog;
uniform float uOutline;
uniform float uSeparate;      // キャラクターを景色から浮かせる強さ
uniform float uGain;          // 露出の逆数（目印の色を、どの土地でも同じ明るさで見せる）
uniform vec4 uRoleColor[6];
uniform int uRingCount;
uniform vec4 uRings[32];      // xy:中心 z:半径 w:役
uniform vec4 uFacing;         // xy:灯守の位置 zw:向き
layout(location = 0) out vec4 oColor;

vec3 worldAt(vec2 uv, float d)
{
    vec4 w = uInvVP * vec4(uv * 2.0 - 1.0, d * 2.0 - 1.0, 1.0);
    return w.xyz / w.w;
}

vec3 shadeHit(Hit h, vec3 ro, vec3 rd)
{
    vec4 p0 = texelFetch(uPal, ivec2(int(h.mat), 0), 0);
    vec3 pos = ro + rd * h.t;
    vec3 lit = sampleGI(pos + h.n * 3.0) + uAmbient * 0.4;
    if (dot(uSunCol, uSunCol) > 0.0)
        lit += uSunCol * max(dot(h.n, uSunDir), 0.0) * visibleCoarse(pos + h.n, uSunDir, 60.0);
    return p0.rgb * (lit + p0.a);
}

// キャラクターの足元に影を落とし、役の色の輪を描く。ボクセルの目に合わせて段々にする
vec3 groundRings(vec3 col, vec2 at)
{
    float shade = 0.0, ring = 0.0;
    vec3 tone = vec3(0.0);
    for (int i = 0; i < uRingCount; ++i)
    {
        float d = distance(at, uRings[i].xy) - uRings[i].z;
        if (d > 3.0) continue;
        shade = max(shade, 1.0 - smoothstep(-1.5, 3.0, d));
        if (abs(d) < 0.62) { ring = 1.0; tone = uRoleColor[int(uRings[i].w + 0.5)].rgb; }
    }
    vec2 d = at - uFacing.xy;
    float ahead = dot(d, uFacing.zw), side = abs(d.x * uFacing.w - d.y * uFacing.z);
    if (dot(uFacing.zw, uFacing.zw) > 0.5 && ahead > 7.6 && side < 12.4 - ahead) { ring = 1.0; tone = uRoleColor[1].rgb; }
    col *= 1.0 - 0.62 * shade;
    return mix(col, tone * uGain * 0.95, ring * 0.9);
}

// キャラクターのまわりに、暗い線と役の色の線を重ねる
vec3 roleOutline(vec3 col, ivec2 px, float self, float dist)
{
    const ivec2 DIRS[8] = ivec2[8](ivec2(1, 0), ivec2(-1, 0), ivec2(0, 1), ivec2(0, -1), ivec2(1, 1), ivec2(-1, 1), ivec2(1, -1), ivec2(-1, -1));
    int unit = int(max(1.0, floor(uRes.y / 720.0 + 0.5)));
    int dark = uRes.y < 420.0 ? 1 : 2, rings = dark * 2; // 内側は暗い線、外側は役の色の線
    for (int r = 1; r <= rings; ++r)
    {
        for (int i = 0; i < 8; ++i)
        {
            if (r > 1 && r == rings && i >= 4) break; // 角を落として丸く見せる
            ivec2 q = px + DIRS[i] * r * unit;
            float a = texelFetch(uG1, q, 0).a;
            if (a < 1.5) continue;
            float d = texelFetch(uDepth, q, 0).r;
            float gap = dist - distance(uEye, worldAt((vec2(q) + 0.5) / uRes, d));
            if (gap < (self > 0.7 ? 5.0 : 0.0)) continue; // 自分の体どうしの段差には引かない
            vec3 tone = uRoleColor[int(a - 0.5)].rgb;
            return r <= dark ? col * 0.10 : mix(col * 0.5, tone * uGain * 0.8, r == dark + 1 ? 0.85 : 0.45);
        }
    }
    return col;
}

void main()
{
    ivec2 px = ivec2(gl_FragCoord.xy);
    float depth = texelFetch(uDepth, px, 0).r;
    vec2 uv = gl_FragCoord.xy / uRes;
    vec3 P = worldAt(uv, depth);
    vec3 V = normalize(uEye - P);
    if (depth >= 1.0)
    {
        oColor = vec4(skyColor(-V), 1.0);
        return;
    }

    vec4 g0 = texelFetch(uG0, px, 0);
    vec4 g1 = texelFetch(uG1, px, 0);
    vec4 g2 = texelFetch(uG2, px, 0);
    vec4 g3 = texelFetch(uG3, px, 0);
    vec3 N = normalize(g1.xyz);
    bool dyn = g1.a > 0.7;
    bool leaf = g1.a > 0.4 && g1.a < 0.6;
    vec3 S = P + g2.xyz;                       // 陰影はボクセル面ごとに1回だけ
    float ao = g2.a;
    vec3 albedo = g0.rgb;
    float gloss = g0.a;
    float jitter = hash13(floor(S * 2.0) + 0.5);
    // 歩く床は、細かい色むらをまわりの平均に寄せ、光る目地や紋を弱めて、上に立つものを見やすくする
    float ground = !dyn && N.y > 0.5 && abs(S.y - 14.0) < 2.6 ? uSeparate : 0.0;
    if (ground > 0.0)
    {
        vec3 c = vec3(S.x, 14.0, S.z);
        vec4 mean = (textureLod(uAlb, gridUV(c + vec3(3, 0, 3)), 0.0) + textureLod(uAlb, gridUV(c + vec3(-3, 0, 3)), 0.0)
                   + textureLod(uAlb, gridUV(c + vec3(3, 0, -3)), 0.0) + textureLod(uAlb, gridUV(c + vec3(-3, 0, -3)), 0.0)) * 0.25;
        albedo = mix(albedo, mean.rgb, 0.55 * ground);
        g3.rgb *= 1.0 - 0.72 * ground;
    }
    vec3 jit3 = hash33(floor(S * 2.0) + 0.5) * 2.0 - 1.0;
    float skipDyn = dyn ? 13.0 : 0.0;
    vec3 O = S + N * (dyn ? 0.8 : 0.03);

    float wide = 0.0;
    if (!dyn)
    {
        wide = textureLod(uAlb, gridUV(S + N * 4.0), 0.0).a * 0.62 + textureLod(uAlb, gridUV(S + N * 9.0), 0.0).a * 0.38;
    }
    ao *= 1.0 - 0.6 * clamp(wide * 1.3 - 0.12, 0.0, 1.0);

    // 間接光 + 環境光
    vec3 gi = sampleGI(S + N * 3.2);
    vec3 diffuse = (gi + uAmbient * (0.62 + 0.38 * N.y)) * ao;
    vec3 spec = vec3(0.0);
    float shin = mix(6.0, 220.0, gloss * gloss);
    float specK = gloss * gloss * 2.2;

    // 太陽・月（柔らかい影のために光の向きをボクセルごとに少しずらす）
    if (dot(uSunCol, uSunCol) > 0.0)
    {
        vec3 L = normalize(uSunDir + jit3 * 0.022);
        float ndl = dot(N, uSunDir);
        float w = leaf ? clamp(ndl * 0.6 + 0.5, 0.0, 1.0) : max(ndl, 0.0);
        if (w > 0.0)
        {
            float vis = visible(O, L, 260.0, skipDyn);
            if (leaf) vis = mix(vis, 1.0, 0.18);
            diffuse += uSunCol * w * vis;
            vec3 H = normalize(L + V);
            spec += uSunCol * specK * pow(max(dot(N, H), 0.0), shin) * vis;
        }
    }

    // 点光源（ランタン・松明・わざの光）
    int count = lightCount();
    for (int i = 0; i < count; ++i)
    {
        vec4 lp, lc;
        if (!fetchLight(i, S, lp, lc)) continue;
        vec3 toL = lp.xyz - S;
        float d = length(toL);
        if (d > lp.w) continue;
        vec3 L = toL / max(d, 1e-3);
        float ndl = dot(N, L);
        float wrap = (leaf || dyn) ? clamp(ndl * 0.75 + 0.25, 0.0, 1.0) : max(ndl, 0.0);
        float att = attenuation(d, lp.w);
        vec3 e = lc.rgb * att * wrap;
        if (max(e.r, max(e.g, e.b)) < 0.006) continue;
        vec3 target = lp.xyz + jit3 * lc.a;
        vec3 sd = target - O;
        float sl = length(sd);
        float vis = visible(O, sd / sl, sl - 1.5, max(skipDyn, i < uDynLights ? 0.0 : 0.0));
        diffuse += e * vis;
        vec3 H = normalize(L + V);
        // 動く光（灯りの補助やわざ）は光源の姿がないので、水面や氷に丸く映り込ませない
        float mirror = i < uDynLights ? 0.12 : 0.6;
        spec += lc.rgb * att * specK * mirror * pow(max(dot(N, H), 0.0), shin) * vis * step(0.0, ndl);
    }

    vec3 col = albedo * diffuse + spec + g3.rgb;

    // 鏡のような床・氷・磨いた石はレイトレースで映り込みを作る
    if (g3.a > 0.01)
    {
        vec3 R = reflect(-V, N);
        float fres = g3.a * (0.35 + 0.65 * pow(1.0 - max(dot(N, V), 0.0), 3.0));
        Hit h = trace(P + N * 0.05, normalize(R + jit3 * (1.0 - gloss) * 0.10), 150.0, 0.0, 90);
        vec3 rc = h.hit ? shadeHit(h, P, R) : skyColor(R) * 0.6;
        col = mix(col, rc, clamp(fres, 0.0, 1.0));
    }

    float t = distance(uEye, P);
    // キャラクターは輪郭に光を回して背景から浮かせる
    if (dyn)
    {
        float rim = pow(1.0 - max(dot(N, V), 0.0), 2.5);
        col += (gi * 1.4 + uSkyTop * 0.25) * rim * (albedo * 0.6 + 0.22);
        if (g1.a > 1.5)
        {
            // 暗い土地でも形がわかるよう下限の明るさを与え、縁に役の色を差す
            col += (albedo * 0.16 + uRoleColor[int(g1.a - 0.5)].rgb * rim * 0.22) * uGain * uSeparate;
        }
    }
    else if (uSeparate > 0.0)
    {
        // 景色は色と明るさを抑え、まぶしいところほど強く沈める
        float l = dot(col, vec3(0.2126, 0.7152, 0.0722));
        col = mix(col, vec3(l), 0.20 * uSeparate) * mix(1.0, 0.76, uSeparate) / (1.0 + 0.45 * uSeparate * l / uGain);
        if (ground > 0.0) col = groundRings(col, S.xz);
    }
    else if (uOutline > 0.0)
    {
        int o = int(max(1.0, floor(uRes.y / 720.0 + 0.5)));
        ivec2 ofs[4] = ivec2[4](ivec2(o, 0), ivec2(-o, 0), ivec2(0, o), ivec2(0, -o));
        for (int i = 0; i < 4; ++i)
        {
            float a = texelFetch(uG1, px + ofs[i], 0).a;
            if (a > 0.95 && texelFetch(uDepth, px + ofs[i], 0).r < depth)
            {
                col *= 1.0 - 0.72 * uOutline;
                break;
            }
        }
    }
    if (uSeparate > 0.0) col = roleOutline(col, px, g1.a, t);

    float fog = 1.0 - exp(-t * uDistFog);
    col = mix(col, mix(uFogColor, skyColor(-V), 0.55), fog);
    oColor = vec4(col, 1.0);
}
