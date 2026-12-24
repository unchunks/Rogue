in vec3 vPos;
flat in vec3 vN;
layout(location = 0) out vec4 oAlbedo;   // rgb:色 a:鏡面の鋭さ
layout(location = 1) out vec4 oNormal;   // xyz:法線 a:種別 (0:世界 1:動く物体)
layout(location = 2) out vec4 oOffset;   // xyz:ボクセル面の中心までのずれ a:くぼみの明るさ
layout(location = 3) out vec4 oEmit;     // rgb:発光 a:反射率

void main()
{
    ivec3 c = ivec3(floor(vPos - vN * 0.5));
    uint m = voxAt(c);
    vec4 p0 = texelFetch(uPal, ivec2(int(m), 0), 0);
    vec4 p1 = texelFetch(uPal, ivec2(int(m), 1), 0);
    vec3 col = p0.rgb;
    float emissive = p0.a;
    int kind = int(p1.w + 0.5);
    vec3 cc = vec3(c) + 0.5;

    // 遠くではボクセルが1画素より小さくなるので、色むらを消してちらつきを防ぐ
    float px = max(length(dFdx(vPos)), length(dFdy(vPos)));
    float near = clamp(1.6 - px, 0.0, 1.0);

    float r = hash13(cc);
    col *= 1.0 + (floor(r * 5.0) / 4.0 - 0.5) * 2.0 * p1.z * near;

    // 出っぱった角を明るく、くぼみの縁を暗く（ドット絵の縁取りと同じ考え方）
    vec3 tu = abs(vN.y) > 0.5 ? vec3(1,0,0) : vec3(0,1,0);
    vec3 tv = cross(vN, tu);
    ivec3 iu = ivec3(tu), iv = ivec3(round(tv)), in3 = ivec3(vN);
    float convex = 0.0, occ = 0.0;
    ivec3 ring[4] = ivec3[4](iu, -iu, iv, -iv);
    for (int i = 0; i < 4; ++i)
    {
        convex += solidAt(c + ring[i]) ? 0.0 : 1.0;
        occ += solidAt(c + in3 + ring[i]) ? 1.0 : 0.0;
        occ += solidAt(c + in3 + ring[i] * 2) ? 0.55 : 0.0;
    }
    occ += solidAt(c + in3 + iu + iv) ? 0.7 : 0.0;
    occ += solidAt(c + in3 + iu - iv) ? 0.7 : 0.0;
    occ += solidAt(c + in3 - iu + iv) ? 0.7 : 0.0;
    occ += solidAt(c + in3 - iu - iv) ? 0.7 : 0.0;
    col *= 1.0 + 0.13 * min(convex, 2.0) * near;
    float ao = mix(1.0, 1.0 - 0.72 * clamp(occ / 5.6, 0.0, 1.0), 0.95);

    vec3 emit = col * emissive;
    if (kind == 1)
    {
        // 溶岩: 流れるノイズを段階化し、冷えた殻と光る割れ目を作る
        vec2 q = cc.xz * 0.085;
        float n = vnoise(vec3(q + vec2(uTime * 0.05, uTime * 0.03), uTime * 0.10));
        n = n * 0.65 + 0.35 * vnoise(vec3(q * 2.7 - vec2(uTime * 0.09, 0.0), uTime * 0.16));
        float k = floor(clamp(n * 1.5 - 0.22, 0.0, 1.0) * 6.0) / 6.0;
        vec3 crust = vec3(0.10, 0.022, 0.012), hot = vec3(1.0, 0.26, 0.03), white = vec3(1.0, 0.72, 0.22);
        vec3 g = k < 0.5 ? mix(crust, hot, k * 2.0) : mix(hot, white, k * 2.0 - 1.0);
        col = g * 0.5;
        emit = g * emissive * (0.12 + 1.15 * k * k);
    }
    else if (kind == 2)
    {
        float pulse = 0.72 + 0.28 * sin(uTime * 1.6 + dot(cc, vec3(0.11, 0.05, 0.13)));
        float facet = 0.65 + 0.7 * r;
        emit = col * emissive * pulse * facet * (0.55 + 0.35 * convex);
    }
    else if (kind == 3)
    {
        vec2 q = cc.xy * 0.16;
        float n = vnoise(vec3(q.x, q.y - uTime * 0.55, uTime * 0.35)) * 0.6 + vnoise(vec3(q * 2.3 + vec2(uTime * 0.4, 0.0), uTime * 0.5)) * 0.4;
        n = floor(n * 7.0) / 7.0;
        emit = mix(col * 0.45, vec3(0.85, 1.0, 1.0), smoothstep(0.35, 0.85, n)) * emissive * (0.45 + n * 1.2);
    }
    else if (kind == 5)
    {
        float wave = 0.5 + 0.5 * sin(uTime * 1.3 - length(cc.xz) * 0.12);
        emit = col * emissive * (0.25 + 0.95 * wave * wave);
    }
    else if (kind == 6)
    {
        float s = hash13(vec3(floor(cc.x), floor(cc.z), 3.0));
        float n = vnoise(vec3(cc.x * 0.7, cc.y * 0.22 + uTime * (3.2 + s * 1.2), cc.z * 0.7));
        n = floor(n * 5.0) / 4.0;
        col = mix(col, vec3(0.86, 0.96, 1.0), n * 0.75);
        emit = col * emissive * (0.4 + n);
    }

    vec3 snapped = cc + vN * 0.5;
    vec3 lateral = snapped - vPos;
    oAlbedo = vec4(col, p1.x);
    oNormal = vec4(vN, kind == 4 ? 0.5 : 0.0);
    oOffset = vec4(lateral, ao);
    oEmit = vec4(emit, p1.y);
}
