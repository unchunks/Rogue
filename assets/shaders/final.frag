// アンチエイリアス + ブラウン管 + UIの合成
in vec2 vUV;
uniform sampler2D uSrc;
uniform sampler2D uUI;
uniform vec4 uUIRect;        // 画面上のUI領域 (x, y, w, h) 0〜1
uniform vec2 uUISize;
uniform vec2 uTexel;
uniform vec2 uRes;
uniform int uStyle;
layout(location = 0) out vec4 oColor;

float luma(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }

vec3 fxaa(vec2 uv)
{
    vec3 m = texture(uSrc, uv).rgb;
    float lM = luma(m);
    float lNW = luma(texture(uSrc, uv + vec2(-1, -1) * uTexel).rgb);
    float lNE = luma(texture(uSrc, uv + vec2(1, -1) * uTexel).rgb);
    float lSW = luma(texture(uSrc, uv + vec2(-1, 1) * uTexel).rgb);
    float lSE = luma(texture(uSrc, uv + vec2(1, 1) * uTexel).rgb);
    float lo = min(lM, min(min(lNW, lNE), min(lSW, lSE)));
    float hi = max(lM, max(max(lNW, lNE), max(lSW, lSE)));
    if (hi - lo < max(0.045, hi * 0.13)) return m;
    vec2 dir = vec2(-((lNW + lNE) - (lSW + lSE)), (lNW + lSW) - (lNE + lSE));
    float red = max((lNW + lNE + lSW + lSE) * 0.03125, 0.0078125);
    float inv = 1.0 / (min(abs(dir.x), abs(dir.y)) + red);
    dir = clamp(dir * inv, -8.0, 8.0) * uTexel;
    vec3 a = 0.5 * (texture(uSrc, uv + dir * (1.0 / 3.0 - 0.5)).rgb + texture(uSrc, uv + dir * (2.0 / 3.0 - 0.5)).rgb);
    vec3 b = a * 0.5 + 0.25 * (texture(uSrc, uv - dir * 0.5).rgb + texture(uSrc, uv + dir * 0.5).rgb);
    float lB = luma(b);
    return (lB < lo || lB > hi) ? a : b;
}

void main()
{
    vec2 uv = vUV;
    vec2 q = uv - 0.5;
    if (uStyle == 2)
    {
        uv = 0.5 + q * (1.0 + dot(q, q) * 0.055);
        if (any(lessThan(uv, vec2(0.0))) || any(greaterThan(uv, vec2(1.0)))) { oColor = vec4(0.0, 0.0, 0.0, 1.0); return; }
    }
    vec3 c;
    if (uStyle == 0) c = fxaa(uv);
    else c = texture(uSrc, uv).rgb;

    // UI。整数倍でない拡大でもドットの太さが揃うように境界だけを補間する
    vec2 u = (uv - uUIRect.xy) / uUIRect.zw;
    if (all(greaterThanEqual(u, vec2(0.0))) && all(lessThanEqual(u, vec2(1.0))))
    {
        vec2 tx = vec2(u.x, 1.0 - u.y) * uUISize;
        vec2 fw = max(fwidth(vec2(vUV.x, vUV.y) / uUIRect.zw * uUISize), vec2(1e-4));
        vec2 fl = floor(tx - 0.5) + 0.5;
        vec2 fr = clamp((tx - fl - 0.5) / fw + 0.5, 0.0, 1.0);
        vec4 ui = texture(uUI, (fl + fr) / uUISize);
        c = c * (1.0 - ui.a) + ui.rgb;
    }

    if (uStyle == 2)
    {
        float ph = uv.y * uRes.y;
        float scan = 0.86 + 0.14 * cos(ph * 3.14159 * 2.0 / 3.0);
        int m = int(gl_FragCoord.x) % 3;
        vec3 mask = vec3(m == 0 ? 1.08 : 0.94, m == 1 ? 1.08 : 0.94, m == 2 ? 1.08 : 0.94);
        c = pow(max(c, 0.0), vec3(0.94)) * scan * mask * 1.07;
        c *= 1.0 - smoothstep(0.36, 0.52, max(abs(q.x), abs(q.y))) * 0.35;
        c *= 0.985 + 0.015 * sin(uTime * 110.0);
    }
    oColor = vec4(c, 1.0);
}
