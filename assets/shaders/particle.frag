flat in vec3 vN;
flat in vec4 vColor;
flat in vec3 vCenter;
flat in float vAlpha;
in vec3 vPos;
layout(location = 0) out vec4 oAlbedo;
layout(location = 1) out vec4 oNormal;
layout(location = 2) out vec4 oOffset;
layout(location = 3) out vec4 oEmit;
void main()
{
    oAlbedo = vec4(vColor.rgb, 0.05);
    oNormal = vec4(vN, 0.75);
    oOffset = vec4(vCenter + vN * 0.6 - vPos, 1.0);
    oEmit = vec4(vColor.rgb * vColor.a, 0.0);
}
