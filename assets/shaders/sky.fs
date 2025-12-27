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
    float t = time * 0.02;

    vec3 top = vec3(0.02, 0.08, 0.18);
    vec3 bottom = vec3(0.01, 0.02, 0.05);
    float h = smoothstep(0.0, 1.0, uv.y);
    vec3 col = mix(bottom, top, pow(h, 1.4));

    float glow = exp(-pow((uv.y - 0.25) * 6.0, 2.0));
    col += vec3(0.02, 0.12, 0.2) * glow;

    float band = sin((uv.y + t) * 10.0 + uv.x * 4.0) * 0.5 + 0.5;
    col += vec3(0.02, 0.01, 0.05) * band * 0.2;

    vec2 starUV = uv * vec2(200.0, 100.0);
    float n = hash(floor(starUV));
    float twinkle = 0.7 + 0.3 * sin(time * 2.0 + n * 6.2831);
    float star = step(0.997, n) * twinkle;
    col += vec3(0.8, 0.9, 1.0) * star;

    FragColor = vec4(col, 1.0);
    BrightColor = vec4(0.0, 0.0, 0.0, 1.0);
}
