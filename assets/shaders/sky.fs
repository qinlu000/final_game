#version 330 core
layout (location = 0) out vec4 FragColor;
layout (location = 1) out vec4 BrightColor;

in vec2 TexCoords;

uniform float time;

float hash(vec2 p)
{
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

void main()
{
    vec2 uv = TexCoords;
    float t = time * 0.03;

    vec3 bottom = vec3(0.02, 0.01, 0.03);
    vec3 mid = vec3(0.04, 0.03, 0.08);
    vec3 top = vec3(0.02, 0.05, 0.14);
    float h = smoothstep(0.0, 1.0, uv.y);
    vec3 col = mix(bottom, top, pow(h, 1.3));
    col = mix(col, mid, smoothstep(0.2, 0.7, uv.y) * 0.35);

    float horizon = 0.23;
    float glow = exp(-pow((uv.y - horizon) * 8.0, 2.0));
    col += vec3(0.12, 0.05, 0.2) * glow;
    col += vec3(0.0, 0.12, 0.2) * glow * 0.6;

    float band = sin((uv.y * 8.0 + uv.x * 3.0 + t * 2.5));
    float bandMask = smoothstep(0.2, 0.9, band);
    col += vec3(0.02, 0.1, 0.18) * bandMask * (1.0 - smoothstep(0.0, 0.35, uv.y));

    vec2 p = uv - vec2(0.5, 0.15);
    p.y *= 1.2;
    float r = length(p);
    float ring = smoothstep(0.01, 0.0, abs(fract(r * 10.0) - 0.5) - 0.48);
    float ang = atan(p.y, p.x);
    float rays = smoothstep(0.01, 0.0, abs(fract((ang / 6.2831) * 24.0) - 0.5) - 0.48);
    float domeMask = smoothstep(0.2, 0.8, uv.y);
    col += vec3(0.02, 0.12, 0.25) * (ring + rays) * 0.35 * domeMask;

    float cell = 0.035;
    float id = floor(uv.x / cell);
    float local = fract(uv.x / cell);
    float bHeight = 0.04 + hash(vec2(id, 2.1)) * 0.12;
    float roof = horizon + bHeight;
    float building = step(uv.y, roof) * step(horizon, uv.y);
    vec3 buildingCol = vec3(0.01, 0.01, 0.015);
    col = mix(col, buildingCol, building);

    vec2 wUV = vec2(local * 12.0, (uv.y - horizon) / max(bHeight, 0.001) * 18.0);
    float window = step(0.92, hash(floor(wUV) + vec2(id, 3.7)));
    col += building * window * vec3(0.15, 0.35, 0.6);

    vec2 starUV = uv * vec2(240.0, 120.0);
    float n = hash(floor(starUV));
    float twinkle = 0.7 + 0.3 * sin(time * 2.0 + n * 6.2831);
    float star = step(0.9975, n) * twinkle * smoothstep(0.45, 0.9, uv.y);
    col += vec3(0.7, 0.85, 1.0) * star;

    FragColor = vec4(col, 1.0);
    BrightColor = vec4(0.0, 0.0, 0.0, 1.0);
}
