// 間接光ボリュームの更新。1フレームに1段ずつ光を隣のセルへ伝え、壁では色を拾って跳ね返す
uniform sampler3D uEmi;
uniform int uLayer;
uniform float uBlend;
layout(location = 0) out vec4 oColor;

void main()
{
    ivec3 c = ivec3(int(gl_FragCoord.x), int(gl_FragCoord.y), uLayer); // (x, z, y)
    ivec3 size = textureSize(uAlb, 0);
    vec3 pos = (vec3(c.x, c.z, c.y) + 0.5) * 4.0;
    vec4 self = texelFetch(uAlb, c, 0);
    vec3 prev = texelFetch(uGI, c, 0).rgb;

    const ivec3 D[6] = ivec3[6](ivec3(1,0,0), ivec3(-1,0,0), ivec3(0,0,1), ivec3(0,0,-1), ivec3(0,1,0), ivec3(0,-1,0));
    const vec3 W[6] = vec3[6](vec3(1,0,0), vec3(-1,0,0), vec3(0,1,0), vec3(0,-1,0), vec3(0,0,1), vec3(0,0,-1));
    vec3 e[6];
    for (int i = 0; i < 6; ++i) e[i] = vec3(0.0);
    bool solid = self.a > 0.7;

    if (!solid)
    {
        if (dot(uSunCol, uSunCol) > 0.0)
        {
            float v = visibleCoarse(pos, uSunDir, 90.0);
            for (int i = 0; i < 6; ++i) e[i] += uSunCol * max(dot(-W[i], uSunDir), 0.0) * v;
        }
        int count = lightCount();
        for (int k = 0; k < count; ++k)
        {
            vec4 lp, lc;
            if (!fetchLight(k, pos, lp, lc)) continue;
            vec3 toL = lp.xyz - pos;
            float d = length(toL);
            if (d > lp.w) continue;
            vec3 L = toL / max(d, 1e-3);
            float v = visibleCoarse(pos, L, max(d - 5.0, 0.0));
            vec3 r = lc.rgb * attenuation(d, lp.w) * v;
            for (int i = 0; i < 6; ++i) e[i] += r * max(dot(-W[i], L), 0.0);
        }
    }

    vec3 acc = vec3(0.0);
    float openSum = 0.0;
    vec3 openAcc = vec3(0.0);
    for (int i = 0; i < 6; ++i)
    {
        ivec3 n = c + D[i];
        if (any(lessThan(n, ivec3(0))) || any(greaterThanEqual(n, size)))
        {
            vec3 sky = i == 2 ? uSkyTop * 0.9 : (i == 3 ? vec3(0.0) : uSkyBottom * 0.35);
            acc += sky;
            openAcc += sky; openSum += 1.0;
            continue;
        }
        vec4 a = texelFetch(uAlb, n, 0);
        vec3 ln = texelFetch(uGI, n, 0).rgb;
        float s = smoothstep(0.30, 0.80, a.a);
        vec3 albedo = a.rgb;
        vec3 bounce = albedo * (e[i] * 0.85 + prev * 0.95);
        acc += mix(ln, bounce, s) + texelFetch(uEmi, n, 0).rgb;
        openAcc += ln * (1.0 - s); openSum += 1.0 - s;
    }
    vec3 outv = solid ? openAcc / max(openSum, 0.5) * 0.9 : acc / 6.0 * 0.985 + texelFetch(uEmi, c, 0).rgb;
    outv = min(outv, vec3(24.0));
    oColor = vec4(mix(prev, outv, uBlend), 1.0);
}
