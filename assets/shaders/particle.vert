layout(location = 0) in vec3 aPos;       // 単位立方体
layout(location = 1) in uvec4 aInfo;
layout(location = 2) in vec4 iPosSize;
layout(location = 3) in vec4 iColor;     // rgb:色 a:発光
layout(location = 4) in vec4 iRot;       // xy:回転 z:縦の伸び a:不透明度
uniform mat4 uVP;
flat out vec3 vN;
flat out vec4 vColor;
flat out vec3 vCenter;
flat out float vAlpha;
out vec3 vPos;

mat3 rot(vec2 a)
{
    float c = cos(a.x), s = sin(a.x), c2 = cos(a.y), s2 = sin(a.y);
    return mat3(c, 0, -s, 0, 1, 0, s, 0, c) * mat3(1, 0, 0, 0, c2, s2, 0, -s2, c2);
}
void main()
{
    mat3 r = rot(iRot.xy);
    vec3 p = (aPos - 0.5) * iPosSize.w * vec3(1.0, iRot.z, 1.0);
    vN = r * NORMALS[int(aInfo.x)];
    vColor = iColor;
    vAlpha = iRot.a;
    vCenter = iPosSize.xyz;
    vPos = iPosSize.xyz + r * p;
    gl_Position = uVP * vec4(vPos, 1.0);
}
