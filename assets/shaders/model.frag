in vec3 vLocal;
in vec3 vPos;
flat in vec3 vLN;
flat in uint vMat;
flat in float vAO;
uniform mat4 uModel;
uniform vec4 uTint;      // rgb:乗算色 a:発光の足し込み
uniform vec4 uFlash;     // rgb:上書き色 a:割合
uniform float uDissolve; // 0:通常 1:完全に消える
uniform float uObjectId;  // 0:縁取りなし 1:縁取りあり 2以上:役つき（灯守・仲間・敵など）
uniform int uPage;       // パレットのページ
layout(location = 0) out vec4 oAlbedo;
layout(location = 1) out vec4 oNormal;
layout(location = 2) out vec4 oOffset;
layout(location = 3) out vec4 oEmit;

void main()
{
    vec3 cell = floor(vLocal - vLN * 0.5);
    if (uDissolve > 0.0 && hash13(cell + 0.5) < uDissolve) discard;
    vec4 p0 = texelFetch(uPal, ivec2(int(vMat), uPage * 2), 0);
    vec4 p1 = texelFetch(uPal, ivec2(int(vMat), uPage * 2 + 1), 0);
    float r = hash13(cell + 0.5);
    vec3 col = p0.rgb * (1.0 + (floor(r * 5.0) / 4.0 - 0.5) * 2.0 * p1.z) * uTint.rgb;
    int kind = int(p1.w + 0.5);
    float pulse = kind == 2 ? 0.75 + 0.25 * sin(uTime * 3.0 + r * 5.0) : 1.0;
    vec3 emit = col * (p0.a * pulse + uTint.a);
    col = mix(col, uFlash.rgb, uFlash.a);
    emit += uFlash.rgb * uFlash.a * 0.7;
    // ボクセル面の中心で陰影を計算する
    vec3 snappedLocal = cell + 0.5 + vLN * 0.5;
    vec3 snapped = (uModel * vec4(snappedLocal, 1.0)).xyz;
    vec3 n = normalize(mat3(uModel) * vLN);
    oAlbedo = vec4(col, p1.x);
    oNormal = vec4(n, 0.75 + clamp(uObjectId, 0.0, 1.0) * 0.25 + max(uObjectId - 1.0, 0.0));
    oOffset = vec4(snapped - vPos, vAO);
    oEmit = vec4(emit, 0.0);
}
