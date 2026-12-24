in vec2 vUV;
uniform sampler2D uSrc;
uniform vec2 uTexel;
uniform float uGain;
layout(location = 0) out vec4 oColor;
void main()
{
    vec3 c = texture(uSrc, vUV).rgb * 4.0;
    c += (texture(uSrc, vUV + uTexel * vec2(1, 0)).rgb + texture(uSrc, vUV - uTexel * vec2(1, 0)).rgb
        + texture(uSrc, vUV + uTexel * vec2(0, 1)).rgb + texture(uSrc, vUV - uTexel * vec2(0, 1)).rgb) * 2.0;
    c += texture(uSrc, vUV + uTexel).rgb + texture(uSrc, vUV - uTexel).rgb
       + texture(uSrc, vUV + uTexel * vec2(1, -1)).rgb + texture(uSrc, vUV + uTexel * vec2(-1, 1)).rgb;
    oColor = vec4(c / 16.0 * uGain, 1.0);
}
