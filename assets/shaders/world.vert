layout(location = 0) in vec3 aPos;
layout(location = 1) in uvec4 aInfo; // 面の向き・素材・くぼみ・角番号
uniform mat4 uVP;
out vec3 vPos;
flat out vec3 vN;

const vec3 U[6] = vec3[6](vec3(0,1,0), vec3(0,0,1), vec3(0,0,1), vec3(1,0,0), vec3(1,0,0), vec3(0,1,0));
const vec3 V[6] = vec3[6](vec3(0,0,1), vec3(0,1,0), vec3(1,0,0), vec3(0,0,1), vec3(0,1,0), vec3(1,0,0));

void main()
{
    int f = int(aInfo.x);
    int c = int(aInfo.w);
    float su = (c == 1 || c == 2) ? 1.0 : -1.0;
    float sv = (c >= 2) ? 1.0 : -1.0;
    vPos = aPos;
    vN = NORMALS[f];
    // T字の継ぎ目から背景がのぞかないよう、面をわずかに広げる
    gl_Position = uVP * vec4(aPos + (U[f] * su + V[f] * sv) * 0.012, 1.0);
}
