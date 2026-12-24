in vec2 vUV;
uniform sampler2D uSrc;
uniform vec2 uTexel;
uniform float uThreshold;
layout(location = 0) out vec4 oColor;
vec3 tap(vec2 o)
{
    vec3 c = texture(uSrc, vUV + o * uTexel).rgb;
    if (uThreshold > 0.0)
    {
        float l = max(c.r, max(c.g, c.b));
        c *= smoothstep(uThreshold * 0.6, uThreshold * 1.8, l);
        c /= 1.0 + l * 0.06;   // 極端に明るい点のちらつきを抑える
    }
    return c;
}
void main()
{
    vec3 c = tap(vec2(0.0)) * 0.125;
    c += (tap(vec2(-1, -1)) + tap(vec2(1, -1)) + tap(vec2(-1, 1)) + tap(vec2(1, 1))) * 0.125;
    c += (tap(vec2(-2, 0)) + tap(vec2(2, 0)) + tap(vec2(0, -2)) + tap(vec2(0, 2))) * 0.0625;
    c += (tap(vec2(-2, -2)) + tap(vec2(2, -2)) + tap(vec2(-2, 2)) + tap(vec2(2, 2))) * 0.03125;
    oColor = vec4(c, 1.0);
}
