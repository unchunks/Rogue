// ミニチュア風の被写界深度
in vec2 vUV;
uniform sampler2D uSrc;
uniform sampler2D uDepth;
uniform mat4 uInvVP;
uniform vec3 uEye;
uniform vec2 uTexel;
uniform float uFocus;
uniform float uFocusRange;
uniform float uMaxBlur;
layout(location = 0) out vec4 oColor;

float coc(vec2 uv)
{
    float d = texture(uDepth, uv).r;
    vec4 w = uInvVP * vec4(uv * 2.0 - 1.0, d * 2.0 - 1.0, 1.0);
    float t = distance(w.xyz / w.w, uEye);
    return clamp((abs(t - uFocus) - uFocusRange) / (uFocusRange * 2.2), 0.0, 1.0);
}
void main()
{
    float c0 = coc(vUV);
    vec3 sum = texture(uSrc, vUV).rgb;
    float wsum = 1.0;
    if (uMaxBlur > 0.0)
    {
        for (int i = 1; i <= 28; ++i)
        {
            float a = float(i) * 2.39996323;
            float r = sqrt(float(i) / 28.0);
            vec2 uv = vUV + vec2(cos(a), sin(a)) * r * uMaxBlur * uTexel;
            float c = coc(uv);
            // ピントの合った画素がぼけた側へにじまないようにする
            float w = smoothstep(r - 0.25, r + 0.05, min(c, c0));
            sum += min(texture(uSrc, uv).rgb, vec3(12.0)) * w;
            wsum += w;
        }
    }
    oColor = vec4(sum / wsum, 1.0);
}
