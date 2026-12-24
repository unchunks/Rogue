// 木や壁に隠れたキャラクターの影絵
in vec3 vLocal;
in vec3 vPos;
flat in vec3 vLN;
flat in uint vMat;
flat in float vAO;
uniform mat4 uModel;
uniform sampler2D uDepth;
uniform sampler2D uG1;     // a:種別（動く物体は 0.75 以上）
uniform mat4 uInvVP;
uniform vec3 uEye;
uniform vec2 uRes;
uniform vec4 uTint;      // rgb:影絵の色 a:濃さ
layout(location = 0) out vec4 oColor;
void main()
{
    if (texelFetch(uG1, ivec2(gl_FragCoord.xy), 0).a > 0.6) discard; // ほかのキャラクターや自分の体の陰は透かさない
    float d = texelFetch(uDepth, ivec2(gl_FragCoord.xy), 0).r;
    vec4 w = uInvVP * vec4(gl_FragCoord.xy / uRes * 2.0 - 1.0, d * 2.0 - 1.0, 1.0);
    // 足元の草などは除き、はっきり手前にある物に隠れたところだけ描く
    float hidden = distance(vPos, uEye) - distance(w.xyz / w.w, uEye);
    if (hidden < 7.0) discard;
    vec3 n = normalize(mat3(uModel) * vLN);
    float facing = clamp(dot(n, normalize(uEye - vPos)), 0.0, 1.0);
    vec2 cell = mod(floor(gl_FragCoord.xy / max(1.0, floor(uRes.y / 500.0))), 2.0);
    float a = uTint.a * (0.72 + 0.28 * abs(cell.x - cell.y)); // 細かい市松でドット絵らしく透かす
    oColor = vec4(uTint.rgb * (0.55 + 0.45 * facing) * a, a);
}
