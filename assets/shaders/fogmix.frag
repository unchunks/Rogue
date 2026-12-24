// 体積フォグを4x4でぼかして重ねる
in vec2 vUV;
uniform sampler2D uSrc;     // シーン
uniform sampler2D uFog;
uniform vec2 uTexel;        // フォグ1画素
layout(location = 0) out vec4 oColor;
void main()
{
    vec4 f = vec4(0.0);
    for (int y = -1; y <= 2; ++y)
        for (int x = -1; x <= 2; ++x)
            f += texture(uFog, vUV + (vec2(x, y) - 0.5) * uTexel);
    f /= 16.0;
    vec3 c = texture(uSrc, vUV).rgb;
    oColor = vec4(c * f.a + f.rgb, 1.0);
}
