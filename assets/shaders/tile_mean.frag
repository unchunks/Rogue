// 2D表示のタイル その2: 歩く床の明るさを区画ごとに平均する（残りはミップマップで1画素まで縮める）
uniform sampler2D uLit;
uniform usampler2D uSeen;
uniform usampler2D uCell;
uniform ivec2 uBlock;
layout(location = 0) out vec4 oSum;     // 明るさの平方根の平均, 床の割合

void main()
{
    ivec2 from = ivec2(gl_FragCoord.xy) * uBlock;
    vec2 sum = vec2(0.0);
    for (int y = 0; y < uBlock.y; ++y)
    {
        for (int x = 0; x < uBlock.x; ++x)
        {
            ivec2 c = from + ivec2(x, y);
            uvec4 s = texelFetch(uSeen, c, 0);
            if (s.z == 1u && int(s.y) < GROUND && texelFetch(uCell, ivec2(c.x, int(s.x)) / TILE, 0).r >= CELL_FLOOR)
            {
                sum += vec2(sqrt(dot(texelFetch(uLit, c, 0).rgb, vec3(0.2126, 0.7152, 0.0722))), 1.0);
            }
        }
    }
    oSum = vec4(sum / float(uBlock.x * uBlock.y), 0.0, 1.0);
}
