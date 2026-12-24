// 光の柱・ビーム・衝撃波。明るい床でも色が残るように、下地を少し隠してから足す
flat in vec3 vN;
flat in vec4 vColor;
flat in vec3 vCenter;
flat in float vAlpha;
in vec3 vPos;
uniform sampler2D uDepth;
uniform vec3 uEye;
uniform mat4 uInvVP;
uniform vec2 uRes;
layout(location = 0) out vec4 oColor;
void main()
{
    float d = texelFetch(uDepth, ivec2(gl_FragCoord.xy), 0).r;
    vec4 w = uInvVP * vec4(gl_FragCoord.xy / uRes * 2.0 - 1.0, d * 2.0 - 1.0, 1.0);
    float behind = distance(w.xyz / w.w, uEye) - distance(vPos, uEye);
    float soft = clamp(behind * 0.25, 0.0, 1.0);
    float k = vAlpha * soft;
    oColor = vec4(vColor.rgb * (1.7 + vColor.a) * k, k * 0.6); // vColor.a は上乗せの明るさ
}
