layout(location = 0) in vec3 aPos;
layout(location = 1) in uvec4 aInfo;
uniform mat4 uVP;
uniform mat4 uModel;     // ボクセル単位のローカル座標 → ワールド
out vec3 vLocal;
out vec3 vPos;
flat out vec3 vLN;
flat out uint vMat;
flat out float vAO;

void main()
{
    vLocal = aPos;
    vLN = NORMALS[int(aInfo.x)];
    vMat = aInfo.y;
    vAO = 1.0 - float(aInfo.z) / 7.0 * 0.62;
    vec4 w = uModel * vec4(aPos, 1.0);
    vPos = w.xyz;
    gl_Position = uVP * w;
}
