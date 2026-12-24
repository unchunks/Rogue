in vec3 vPos;
uniform sampler2D uScene;
uniform sampler2D uDepth;
uniform mat4 uInvVP;
uniform vec3 uEye;
uniform vec2 uRes;
uniform vec3 uWaterTint;
uniform vec3 uFogColor;
uniform float uDistFog;
layout(location = 0) out vec4 oColor;

float wave(vec2 p)
{
    return vnoise(vec3(p * 0.13 + vec2(uTime * 0.22, uTime * 0.13), uTime * 0.35)) * 0.6
         + vnoise(vec3(p * 0.31 - vec2(uTime * 0.30, uTime * 0.05), uTime * 0.5)) * 0.4;
}

void main()
{
    if (gl_FragCoord.z > texelFetch(uDepth, ivec2(gl_FragCoord.xy), 0).r) discard;
    vec2 cell = floor(vPos.xz) + 0.5;         // 波もボクセル単位
    vec3 S = vec3(cell.x, vPos.y, cell.y);
    float h0 = wave(cell), hx = wave(cell + vec2(1, 0)), hz = wave(cell + vec2(0, 1));
    vec3 N = normalize(vec3((h0 - hx) * 0.55, 1.0, (h0 - hz) * 0.55));
    vec3 V = normalize(uEye - vPos);
    vec2 uv = gl_FragCoord.xy / uRes;

    // 屈折: 水面下を少しずらして読む
    vec2 ruv = uv + N.xz * 0.030;
    float d0 = texture(uDepth, ruv).r;
    vec4 w = uInvVP * vec4(ruv * 2.0 - 1.0, d0 * 2.0 - 1.0, 1.0);
    vec3 B = w.xyz / w.w;
    if (B.y > vPos.y + 0.2)
    {
        ruv = uv;
        d0 = texture(uDepth, uv).r;
        w = uInvVP * vec4(uv * 2.0 - 1.0, d0 * 2.0 - 1.0, 1.0);
        B = w.xyz / w.w;
    }
    float thick = clamp(distance(B, vPos), 0.0, 60.0);
    vec3 under = texture(uScene, ruv).rgb;
    vec3 gi = sampleGI(S + vec3(0.0, 3.0, 0.0)) + uAmbient;
    vec3 absorb = exp(-(vec3(1.0) - uWaterTint) * thick * 0.17);
    // 水底で揺れる光の網
    float ca = vnoise(vec3(floor(B.xz) * 0.35, uTime * 0.9));
    float caustic = pow(1.0 - abs(ca * 2.0 - 1.0), 6.0);
    vec3 col = under * absorb * (1.0 + caustic * 0.9) + uWaterTint * gi * (1.0 - absorb) * 0.55;

    vec3 R = reflect(-V, N);
    Hit h = trace(S + vec3(0.0, 0.05, 0.0), R, 140.0, 0.0, 80);
    vec3 rc;
    if (h.hit)
    {
        vec4 p0 = texelFetch(uPal, ivec2(int(h.mat), 0), 0);
        vec3 hp = S + R * h.t;
        vec3 lit = sampleGI(hp + h.n * 3.0) + uAmbient * 0.5;
        lit += uSunCol * max(dot(h.n, uSunDir), 0.0) * visibleCoarse(hp + h.n, uSunDir, 60.0);
        rc = p0.rgb * (lit + p0.a);
    }
    else rc = skyColor(R);
    float fres = 0.08 + 0.75 * pow(1.0 - max(dot(N, V), 0.0), 3.0);
    col = mix(col, rc, fres);

    // きらめき
    vec3 sparkle = vec3(0.0);
    if (dot(uSunCol, uSunCol) > 0.0)
        sparkle += uSunCol * pow(max(dot(N, normalize(uSunDir + V)), 0.0), 180.0) * 3.0 * visibleCoarse(S, uSunDir, 80.0);
    int count = lightCount();
    for (int i = 0; i < count; ++i)
    {
        vec4 lp, lc;
        if (!fetchLight(i, S, lp, lc)) continue;
        vec3 L = lp.xyz - S;
        float d = length(L);
        if (d > lp.w) continue;
        sparkle += lc.rgb * attenuation(d, lp.w) * pow(max(dot(N, normalize(L / d + V)), 0.0), 120.0) * 1.6;
    }
    col += sparkle;

    // 岸の泡: 隣に岩がある水面を白く縁取り、時間で寄せて返す
    ivec3 c = ivec3(floor(vec3(vPos.x, vPos.y - 0.5, vPos.z)));
    float foam = 0.0;
    float reach = 1.0 + 1.4 * (0.5 + 0.5 * sin(uTime * 1.4 + (cell.x + cell.y) * 0.23));
    for (int i = 1; i <= 2; ++i)
    {
        float k = float(i) <= reach ? 1.0 : 0.0;
        foam = max(foam, k * float(solidAt(c + ivec3(i, 0, 0)) || solidAt(c - ivec3(i, 0, 0)) || solidAt(c + ivec3(0, 0, i)) || solidAt(c - ivec3(0, 0, i))));
    }
    foam *= step(0.35, hash13(vec3(cell, floor(uTime * 2.0))));
    col = mix(col, (gi + uSunCol * 0.6 + 0.05) * vec3(0.85, 0.95, 1.0), foam * 0.62);

    float t = distance(uEye, vPos);
    col = mix(col, mix(uFogColor, skyColor(-V), 0.55), 1.0 - exp(-t * uDistFog));
    oColor = vec4(col, 1.0);
}
