// 体積フォグ（半解像度）。間接光ボリュームを通すので、壁の向こうの光は漏れない
in vec2 vUV;
uniform sampler2D uDepth;
uniform mat4 uInvVP;
uniform vec3 uEye;
uniform float uFogDensity;
uniform float uFogHeight;
uniform float uShafts;
uniform vec3 uFogColor;
layout(location = 0) out vec4 oColor;

void main()
{
    ivec2 px = ivec2(gl_FragCoord.xy);
    float depth = texelFetch(uDepth, px * 2, 0).r;
    vec4 w = uInvVP * vec4(vUV * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
    vec3 P = w.xyz / w.w;
    vec3 rd = P - uEye;
    float tend = min(length(rd), 900.0);
    rd = normalize(rd);

    // 格子の箱に入っている区間だけを進む
    vec3 inv = 1.0 / mix(rd, vec3(1e-5), lessThan(abs(rd), vec3(1e-5)));
    vec3 ta = (vec3(0.0) - uEye) * inv, tb = (uGrid - uEye) * inv;
    vec3 tn = min(ta, tb), tf = max(ta, tb);
    float t0 = max(max(tn.x, max(tn.y, tn.z)), 0.0);
    float t1 = min(min(tf.x, min(tf.y, tf.z)), tend);
    if (t1 <= t0) { oColor = vec4(0.0, 0.0, 0.0, 1.0); return; }

    const int STEPS = 26;
    float dt = (t1 - t0) / float(STEPS);
    // 4x4の規則的なずらし（あとで4x4のぼかしで打ち消す）
    int b = (px.x & 3) + (px.y & 3) * 4;
    int bayer[16] = int[16](0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5);
    float t = t0 + dt * (float(bayer[b]) + 0.5) / 16.0;
    vec3 sum = vec3(0.0);
    float trans = 1.0;
    float cosS = dot(rd, uSunDir);
    float phase = 0.35 + 1.5 * pow(max(cosS * 0.5 + 0.5, 0.0), 6.0);
    bool sun = dot(uSunCol, uSunCol) > 0.0 && uShafts > 0.0;
    for (int i = 0; i < STEPS; ++i)
    {
        vec3 p = uEye + rd * t;
        float n = vnoise(p * 0.035 + vec3(uTime * 0.10, -uTime * 0.03, uTime * 0.06));
        float h = exp(-max(p.y - uFogHeight * 0.45, 0.0) / max(uFogHeight, 1.0));
        float dens = uFogDensity * (0.35 + 1.3 * n) * h;
        vec3 light = sampleGI(p) * 1.35 + uFogColor;
        if (sun) light += uSunCol * phase * uShafts * visibleCoarse(p, uSunDir, 110.0);
        float a = 1.0 - exp(-dens * dt);
        sum += light * a * trans;
        trans *= 1.0 - a;
        t += dt;
    }
    oColor = vec4(sum, trans);
}
