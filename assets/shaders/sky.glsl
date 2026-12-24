// 空。雲と星もボクセル風に量子化する
uniform int uSkyKind;

vec3 skyColor(vec3 rd)
{
    float h = clamp(rd.y, -0.15, 1.0);
    vec3 col = mix(uSkyBottom, uSkyTop, pow(clamp(h * 1.25 + 0.12, 0.0, 1.0), 0.62));
    if (uSkyKind == 0) return col;

    float sd = max(dot(rd, uSunDir), 0.0);
    vec3 sunTint = uSunCol / max(max(uSunCol.r, max(uSunCol.g, uSunCol.b)), 1e-3);
    if (uSkyKind != 3)
    {
        col += sunTint * (pow(sd, 6.0) * 0.28 + pow(sd, 48.0) * 0.55);
        col = mix(col, sunTint * 7.0, smoothstep(0.9982, 0.9990, sd));
    }

    if (rd.y > 0.01)
    {
        if (uSkyKind == 3 || uSkyKind == 2)
        {
            // 星（格子状に並べて四角く光らせる）
            vec2 g = rd.xz / (rd.y + 0.35) * 90.0;
            vec2 id = floor(g);
            float r = hash13(vec3(id, 7.0));
            float tw = 0.55 + 0.45 * sin(uTime * (1.0 + r * 3.0) + r * 60.0);
            float size = r > 0.996 ? 0.5 : 0.28;
            vec2 q = abs(fract(g) - 0.5);
            float s = step(max(q.x, q.y), size) * step(0.982, r) * tw;
            col += mix(vec3(0.7, 0.85, 1.0), vec3(1.0, 0.85, 0.6), fract(r * 91.0)) * s * (uSkyKind == 3 ? 1.6 : 0.35) * smoothstep(0.02, 0.3, rd.y);
        }
        if (uSkyKind == 3)
        {
            // 月と天の川
            float moon = dot(rd, uSunDir);
            col += vec3(0.55, 0.7, 1.0) * (pow(max(moon, 0.0), 24.0) * 0.22 + pow(max(moon, 0.0), 220.0) * 0.6);
            vec3 r = normalize(cross(uSunDir, vec3(0, 1, 0))), u = cross(r, uSunDir);
            vec2 mp = vec2(dot(rd, r), dot(rd, u)) * 1.0;
            vec2 mq = (floor(mp * 220.0) + 0.5) / 220.0;
            if (moon > 0.0 && length(mq) < 0.062)
            {
                float crater = vnoise(vec3(mq * 60.0, 3.0));
                col = vec3(1.0, 0.97, 0.86) * (2.1 - crater * 0.9);
            }
            float band = exp(-pow(dot(rd, normalize(vec3(0.6, 0.35, -0.5))) * 3.2, 2.0));
            col += vec3(0.16, 0.12, 0.28) * band * vnoise(rd * 7.0) * 0.9;
        }
        // 平面に投影したブロック雲
        vec2 cp = rd.xz / (rd.y + 0.12) * 6.0 + vec2(uTime * 0.035, 0.0);
        vec2 cq = floor(cp * 5.0) / 5.0;
        float n = vnoise(vec3(cq * 0.55, 1.7)) * 0.62 + vnoise(vec3(cq * 1.3, 4.1)) * 0.38;
        float n2 = vnoise(vec3((cq + vec2(0.2, -0.2)) * 0.55, 1.7)) * 0.62 + vnoise(vec3((cq + vec2(0.2, -0.2)) * 1.3, 4.1)) * 0.38;
        float cover = smoothstep(0.54, 0.60, n);
        vec3 lit = mix(uSkyBottom * 1.1, vec3(1.0), 0.45) * mix(vec3(1.0), sunTint, 0.7);
        vec3 cloud = lit * (uSkyKind == 3 ? 0.10 : 0.95) * (0.78 + 0.5 * clamp((n - n2) * 6.0, -0.4, 0.8));
        col = mix(col, cloud, cover * smoothstep(0.02, 0.22, rd.y) * (uSkyKind == 3 ? 0.55 : 0.85));
    }
    return col;
}
