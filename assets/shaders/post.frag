// 露出・色調・レトロ表現
in vec2 vUV;
uniform sampler2D uSrc;
uniform sampler2D uBloomTex;
uniform float uExposure;
uniform float uBloom;
uniform float uSaturation;
uniform float uContrast;
uniform vec3 uTint;
uniform float uFade;         // 0:通常 1:暗転
uniform vec3 uFadeColor;
uniform vec4 uHurt;          // rgb:色 a:強さ（被弾・回復の縁取り）
uniform vec2 uRes;
uniform int uStyle;          // 0:HD 1:ドット 2:ブラウン管
layout(location = 0) out vec4 oColor;

vec3 tonemap(vec3 x)
{
    // 彩度を保ちながら白へ抜けるフィルム調
    x = max(x, 0.0);
    float l = max(x.r, max(x.g, x.b));
    vec3 a = (x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14);
    float lt = (l * (2.51 * l + 0.03)) / (l * (2.43 * l + 0.59) + 0.14);
    vec3 b = x * (lt / max(l, 1e-4));
    return clamp(mix(a, b, 0.45), 0.0, 1.0);
}
void main()
{
    vec2 q = vUV - 0.5;
    float ca = dot(q, q) * 0.0022;
    vec3 c;
    c.r = texture(uSrc, vUV + q * ca).r;
    c.g = texture(uSrc, vUV).g;
    c.b = texture(uSrc, vUV - q * ca).b;
    c += texture(uBloomTex, vUV).rgb * uBloom * 0.16;
    c *= uExposure * uTint;
    c = tonemap(c);
    c = pow(c, vec3(1.0 / 2.2));
    float g = dot(c, vec3(0.299, 0.587, 0.114));
    c = mix(vec3(g), c, uSaturation);
    c = (c - 0.5) * uContrast + 0.5;
    // 影を青く、明部を暖かく
    c += mix(vec3(-0.006, 0.0, 0.016), vec3(0.014, 0.006, -0.012), smoothstep(0.15, 0.8, g));
    float vig = 1.0 - smoothstep(0.30, 0.98, length(q * vec2(1.05, 1.15)) * 1.15) * 0.52;
    c *= vig;
    float edge = smoothstep(0.22, 0.75, length(q * vec2(1.0, 1.1)));
    c = mix(c, uHurt.rgb, edge * uHurt.a);

    // 8x8組織的ディザで階調を減らす。HDでは気付かない程度、ドットでははっきり
    ivec2 p = ivec2(gl_FragCoord.xy);
    int bx = p.x & 7, by = p.y & 7;
    int v = 0;
    for (int i = 0; i < 3; ++i)
    {
        int xb = (bx >> i) & 1, yb = (by >> i) & 1;
        v |= ((xb ^ yb) << (5 - 2 * i)) | (yb << (4 - 2 * i));
    }
    float dither = (float(v) + 0.5) / 64.0 - 0.5;
    float levels = uStyle == 0 ? 96.0 : 20.0;
    c = floor(c * levels + 0.5 + dither * 0.85) / levels;
    c = mix(c, uFadeColor, uFade);
    oColor = vec4(clamp(c, 0.0, 1.0), dot(c, vec3(0.299, 0.587, 0.114)));
}
