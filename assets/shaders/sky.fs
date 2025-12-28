#version 330 core
layout (location = 0) out vec4 FragColor;
layout (location = 1) out vec4 BrightColor;

in vec2 TexCoords;

uniform float time;
uniform mat4 invView;
uniform mat4 invProj;
uniform float uConstellationStrength;
uniform float uMeteorStrength;
uniform float uMeteorShower;
uniform float uMeteorShowerStart;
uniform float uRockStrength;
uniform float uDitherStrength;

const float PI = 3.14159265359;

float hash12(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float hash13(vec3 p) { return fract(sin(dot(p, vec3(127.1, 311.7, 74.7))) * 43758.5453); }

float gaussianFalloff(float delta, float radius) {
    float r = max(radius, 0.0004);
    return exp(-delta * delta / (r * r));
}

float noise3(vec3 p) {
    vec3 i = floor(p);
    vec3 f = fract(p);
    vec3 u = f * f * (3.0 - 2.0 * f);
    float n000 = hash13(i + vec3(0.0, 0.0, 0.0));
    float n100 = hash13(i + vec3(1.0, 0.0, 0.0));
    float n010 = hash13(i + vec3(0.0, 1.0, 0.0));
    float n110 = hash13(i + vec3(1.0, 1.0, 0.0));
    float n001 = hash13(i + vec3(0.0, 0.0, 1.0));
    float n101 = hash13(i + vec3(1.0, 0.0, 1.0));
    float n011 = hash13(i + vec3(0.0, 1.0, 1.0));
    float n111 = hash13(i + vec3(1.0, 1.0, 1.0));
    float nx00 = mix(n000, n100, u.x);
    float nx10 = mix(n010, n110, u.x);
    float nx01 = mix(n001, n101, u.x);
    float nx11 = mix(n011, n111, u.x);
    float nxy0 = mix(nx00, nx10, u.y);
    float nxy1 = mix(nx01, nx11, u.y);
    return mix(nxy0, nxy1, u.z);
}

float fbm3(vec3 p) {
    float v = 0.0;
    float a = 0.5;
    for (int i = 0; i < 4; ++i) {
        v += a * noise3(p);
        p *= 2.0;
        a *= 0.5;
    }
    return v;
}

// Simple & futuristic: a hex-ring with a bright core.
const int STAR_COUNT = 9;
const vec2 STAR_POS[STAR_COUNT] = vec2[](
    vec2( 0.00,  0.50), // 0: North
    vec2( 0.50,  0.00), // 1: East
    vec2( 0.00, -0.50), // 2: South
    vec2(-0.50,  0.00), // 3: West
    vec2( 0.00,  0.00), // 4: Center
    vec2( 0.15,  0.15), // 5: NE
    vec2( 0.15, -0.15), // 6: SE
    vec2(-0.15, -0.15), // 7: SW
    vec2(-0.15,  0.15)  // 8: NW
);

// Angular radii (radians) for constellation stars. Smaller = sharper.
const float STAR_SIZE[STAR_COUNT] = float[](
    0.0035, 0.0035, 0.0035, 0.0035, // N, E, S, W
    0.0055,                         // Center (Big)
    0.0025, 0.0025, 0.0025, 0.0025  // Diagonals (Small)
);

// Base direction for the constellation cluster (in front of the default camera / tank heading).
const vec3 CONSTELLATION_CENTER_DIR = normalize(vec3(0.10, 0.72, -0.68));

// Scale of STAR_POS offsets; smaller = more compact (appears "farther"/smaller in view).
const float CONSTELLATION_SPREAD = 0.45;

const int STAR_LINE_COUNT = 12;
const ivec2 STAR_LINES[STAR_LINE_COUNT] = ivec2[](
    ivec2(0, 4), ivec2(1, 4), ivec2(2, 4), ivec2(3, 4), // Cross
    ivec2(0, 5), ivec2(5, 1), // NE Edge
    ivec2(1, 6), ivec2(6, 2), // SE Edge
    ivec2(2, 7), ivec2(7, 3), // SW Edge
    ivec2(3, 8), ivec2(8, 0)  // NW Edge
);

const int METEOR_COUNT = 3;
const vec2 METEOR_ORIGIN[METEOR_COUNT] = vec2[](
    vec2(0.10, 0.74),
    vec2(0.62, 0.64),
    vec2(0.28, 0.52)
);

const vec2 METEOR_DIR_RAW[METEOR_COUNT] = vec2[](
    vec2(1.0, -0.22),
    vec2(1.0, -0.28),
    vec2(1.0, -0.18)
);

// Cycles per second (period ~= 1 / speed). The meteor is only visible for a short phase window.
const float METEOR_SPEED[METEOR_COUNT] = float[](0.060, 0.085, 0.072);
const float METEOR_OFFSET[METEOR_COUNT] = float[](0.17, 0.39, 0.71);
const float METEOR_TRAVEL[METEOR_COUNT] = float[](1.25, 1.15, 1.30);

vec3 ConstellationDir(int idx, vec3 center, float spread) {
    vec3 basisUp = vec3(0.0, 1.0, 0.0);
    vec3 right = cross(basisUp, center);
    if (length(right) < 0.001) {
        right = cross(vec3(1.0, 0.0, 0.0), center);
    }
    right = normalize(right);
    vec3 upDir = normalize(cross(center, right));

    vec2 p = STAR_POS[idx] * spread;
    return normalize(center + right * p.x + upDir * p.y);
}

void main() {
    vec2 ndc = TexCoords * 2.0 - 1.0;
    vec4 clip = vec4(ndc, 1.0, 1.0);
    vec4 view = invProj * clip;
    view.xyz /= view.w;
    vec3 dir = normalize((invView * vec4(view.xyz, 0.0)).xyz);

    float v = clamp(dir.y * 0.5 + 0.5, 0.0, 1.0);
    float u = atan(dir.z, dir.x) / (2.0 * PI) + 0.5;

    float t = time * 0.03;
    vec2 uv = vec2(u, v);

    vec3 neonA = vec3(0.18, 0.28, 0.55);
    vec3 neonB = vec3(0.45, 0.25, 0.6);
    vec3 deepA = vec3(0.0008, 0.0014, 0.004);
    vec3 deepB = vec3(0.0025, 0.005, 0.012);
    vec3 deepC = vec3(0.008, 0.018, 0.04);

    vec3 col = mix(deepA, deepC, pow(v, 1.6));
    col = mix(col, deepB, smoothstep(0.08, 0.78, v) * 0.45);

    float horizonHaze = exp(-pow(max(dir.y, 0.0) * 9.0, 2.0));
    col += mix(neonA, neonB, 0.35) * horizonHaze * 0.04;

    vec3 bandAxis = normalize(vec3(0.22, 0.35, 0.91));
    float bandCore = abs(dot(dir, bandAxis));
    float band = exp(-pow(bandCore * 6.0, 2.0));

    float dustA = fbm3(dir * 7.5 + vec3(0.0, t * 0.05, 1.1));
    float dustB = fbm3(dir * 12.0 + vec3(3.7, t * 0.06, 4.1));
    float dustLanes = clamp(smoothstep(0.35, 0.75, dustA) * 0.7 + smoothstep(0.4, 0.8, dustB) * 0.5, 0.0, 1.0);

    float clumps = smoothstep(0.4, 0.85, fbm3(dir * 4.2 + vec3(2.1, t * 0.05, 1.4)));
    float bandMask = band * (1.0 - dustLanes * 0.6);

    vec3 bandCol = mix(neonA * 0.8, neonB, clumps);
    col += bandCol * bandMask * (0.45 + 0.35 * clumps);

    vec3 warp = vec3(
        fbm3(dir * 2.3 + vec3(1.7, t * 0.04, 0.0)),
        fbm3(dir * 2.3 + vec3(7.3, t * 0.04, 1.0)),
        fbm3(dir * 2.3 + vec3(13.1, t * 0.04, 2.0))
    ) - 0.5;

    vec3 nebulaP = dir * 3.8 + warp * 1.3;
    float nebula = smoothstep(0.48, 0.88, fbm3(nebulaP));
    vec3 nebulaCol = mix(deepB, neonB, 0.55 + 0.25 * clumps);
    nebulaCol = mix(nebulaCol, neonA, smoothstep(0.2, 0.85, v));
    col += nebulaCol * nebula * bandMask * 0.5;

    vec2 coreCenter = vec2(0.18, 0.48);
    vec2 coreDelta = vec2(min(abs(uv.x - coreCenter.x), 1.0 - abs(uv.x - coreCenter.x)), uv.y - coreCenter.y);
    coreDelta *= vec2(1.0, 1.4);
    float coreGlow = exp(-dot(coreDelta, coreDelta) * 120.0) * bandMask;
    col += mix(neonA, neonB, 0.65) * coreGlow * 0.6;

    vec3 beltAxis = normalize(vec3(-0.08, 0.97, 0.23));
    float beltCore = abs(dot(dir, beltAxis));
    float belt = exp(-pow(beltCore * 10.0, 2.0));
    float beltNoise = fbm3(dir * 10.0 + vec3(0.0, t * 0.03, 0.0));
    float beltDust = smoothstep(0.35, 0.8, beltNoise) * belt;
    vec3 beltCol = mix(vec3(0.12, 0.16, 0.25), vec3(0.35, 0.45, 0.65), beltNoise);
    col += beltCol * beltDust * 0.35;

    vec3 rockCell = floor(dir * 900.0 + beltAxis * 140.0);
    float rockNoise = hash13(rockCell);
    float rock = step(0.994, rockNoise) * belt;
    vec3 rockTint = mix(vec3(0.35, 0.5, 0.8), vec3(0.75, 0.65, 1.0), hash13(rockCell + 3.1));
    col += rockTint * rock * 0.8 * clamp(uRockStrength, 0.0, 1.0);

    float constellation = 0.0;
    float starBloom = 0.0;
    vec3 constellationColor = vec3(1.10, 0.95, 0.75);

    vec3 constellationCenter = CONSTELLATION_CENTER_DIR;

    float constellationStrength = clamp(uConstellationStrength, 0.0, 1.0);
    if (constellationStrength > 0.001) {
        for (int i = 0; i < STAR_COUNT; ++i) {
            vec3 starDir = ConstellationDir(i, constellationCenter, CONSTELLATION_SPREAD);
            float dotCos = clamp(dot(dir, starDir), -1.0, 1.0);
            float ang = acos(dotCos);
            float core = gaussianFalloff(ang, STAR_SIZE[i]);
            float halo = gaussianFalloff(ang, STAR_SIZE[i] * 3.4);

            float rnd = hash12(vec2(float(i) * 12.7, 3.1));
            float twinkle = 0.80 + 0.20 * sin(time * (1.6 + rnd * 2.4) + rnd * 6.2831);

            bool isCore = (i == STAR_COUNT - 1);
            float baseIntensity = isCore ? 0.34 : (0.22 + 0.06 * float(i % 2));
            float intensity = baseIntensity * constellationStrength * twinkle;

            float star = core + halo * 0.35;
            constellation += star * intensity;
            starBloom = max(starBloom, core * intensity * 2.0 + halo * intensity * 0.5);
        }

        for (int i = 0; i < STAR_LINE_COUNT; ++i) {
            vec3 a = ConstellationDir(STAR_LINES[i].x, constellationCenter, CONSTELLATION_SPREAD);
            vec3 b = ConstellationDir(STAR_LINES[i].y, constellationCenter, CONSTELLATION_SPREAD);
            vec3 axis = normalize(cross(a, b));
            float segLen = acos(clamp(dot(a, b), -1.0, 1.0));
            float distToPlane = abs(dot(dir, axis));
            float angA = acos(clamp(dot(dir, a), -1.0, 1.0));
            float angB = acos(clamp(dot(dir, b), -1.0, 1.0));
            float sum = angA + angB;
            float within = 1.0 - smoothstep(segLen + 0.015, segLen + 0.060, sum);
            float width = 0.00235;
            float coreLine = smoothstep(width, width * 0.45, distToPlane) * within;
            float haloLine = smoothstep(width * 2.6, width * 0.95, distToPlane) * within;
            float line = coreLine + haloLine * 0.35;

            float lineIntensity = 0.075 * constellationStrength;
            constellation += line * lineIntensity;
            starBloom = max(starBloom, coreLine * lineIntensity * 0.55 + haloLine * lineIntensity * 0.25);
        }
    }

    vec3 meteorAdd = vec3(0.0);
    float meteorStrength = clamp(uMeteorStrength, 0.0, 1.0);
    if (meteorStrength > 0.001) {
        for (int i = 0; i < METEOR_COUNT; ++i) {
            vec2 mDir = normalize(METEOR_DIR_RAW[i]);
            float phase = fract(time * METEOR_SPEED[i] + METEOR_OFFSET[i]);

            float fadeIn = smoothstep(0.015, 0.045, phase);
            float fadeOut = 1.0 - smoothstep(0.110, 0.145, phase);
            float active = fadeIn * fadeOut;
            if (active <= 0.0001) continue;

            vec2 head = METEOR_ORIGIN[i] + mDir * (phase * METEOR_TRAVEL[i]);
            head.x = fract(head.x);

            active *= step(0.0, head.y) * step(head.y, 1.0);

            vec2 d = uv - head;
            d.x -= floor(d.x + 0.5);

            vec2 perpDir = vec2(-mDir.y, mDir.x);
            float along = dot(d, mDir);
            float perp = dot(d, perpDir);

            float width = 0.0012;
            float length = 0.018;
            float headSize = 0.0032;

            float behind = smoothstep(0.0, 0.004, -along);
            float tailT = max(-along, 0.0);
            float tail = exp(-tailT / length);
            float streak = gaussianFalloff(perp, width) * tail * behind;
            float headGlow = gaussianFalloff(perp, width * 0.85) * gaussianFalloff(along, headSize);

            float intensity = (streak + headGlow * 2.0) * active * meteorStrength;
            float tailMix = clamp(tailT / (length * 2.2), 0.0, 1.0);
            vec3 meteorHeadColor = vec3(1.10, 0.98, 0.85);
            vec3 meteorTailColor = vec3(0.55, 0.78, 1.05);
            vec3 meteorColor = mix(meteorHeadColor, meteorTailColor, tailMix);
            meteorAdd += meteorColor * intensity * 0.55;

            starBloom = max(starBloom, intensity * 0.18);
        }

        float showerStrength = meteorStrength * clamp(uMeteorShower, 0.0, 1.0);
        if (showerStrength > 0.001) {
            // Burst-style meteor shower: multiple meteors spawn together, slower than single meteors.
            const int SHOWER_COUNT = 18;
            const float SHOWER_PERIOD = 4.0; // seconds between bursts

            float showerTime = max(time - uMeteorShowerStart, 0.0);
            float eventId = floor(showerTime / SHOWER_PERIOD);
            float eventT = showerTime - eventId * SHOWER_PERIOD;

            float globalGate = smoothstep(0.0, 0.10, eventT) * (1.0 - smoothstep(2.60, 3.10, eventT));
            if (globalGate > 0.0001) {
                float baseX = hash12(vec2(eventId, 13.7));
                float baseY = mix(0.70, 0.86, hash12(vec2(eventId, 17.4)));
                float baseSlope = mix(-0.58, -0.20, hash12(vec2(eventId, 21.9)));

                for (int i = 0; i < SHOWER_COUNT; ++i) {
                    float fi = float(i);

                    float delay = hash12(vec2(eventId + 3.1, fi + 31.3)) * 0.22;
                    float life = mix(2.00, 2.80, hash12(vec2(eventId + 7.7, fi + 37.9)));
                    float local = eventT - delay;
                    float progress = local / life;

                    float active = globalGate * step(0.0, progress) * step(progress, 1.0);
                    if (active <= 0.0001) continue;

                    float fade = smoothstep(0.00, 0.08, progress) * (1.0 - smoothstep(0.70, 1.00, progress));
                    active *= fade;

                    float slopeJitter = (hash12(vec2(eventId + 11.9, fi + 41.7)) - 0.5) * 0.08;
                    vec2 mDir = normalize(vec2(-1.0, baseSlope + slopeJitter));

                    float spreadX = (hash12(vec2(eventId + 15.3, fi + 53.3)) - 0.5) * 0.30;
                    float spreadY = (hash12(vec2(eventId + 19.1, fi + 57.1)) - 0.5) * 0.10;
                    vec2 origin = vec2(fract(baseX + spreadX), clamp(baseY + spreadY, 0.52, 0.90));

                    float travel = mix(0.40, 0.65, hash12(vec2(eventId + 23.5, fi + 61.9)));
                    vec2 head = origin + mDir * (progress * travel);
                    head.x = fract(head.x);

                    active *= step(-0.05, head.y) * step(head.y, 1.05);
                    if (active <= 0.0001) continue;

                    vec2 d = uv - head;
                    d.x -= floor(d.x + 0.5);

                    vec2 perpDir = vec2(-mDir.y, mDir.x);
                    float along = dot(d, mDir);
                    float perp = dot(d, perpDir);

                    float width = 0.0010;
                    float length = 0.014;
                    float headSize = 0.0028;

                    float behind = smoothstep(0.0, 0.004, -along);
                    float tailT = max(-along, 0.0);
                    float tail = exp(-tailT / length);
                    float streak = gaussianFalloff(perp, width) * tail * behind;
                    float headGlow = gaussianFalloff(perp, width * 0.85) * gaussianFalloff(along, headSize);

                    float intensity = (streak + headGlow * 2.0) * active * showerStrength;
                    float tailMix = clamp(tailT / (length * 2.2), 0.0, 1.0);
                    vec3 meteorHeadColor = vec3(1.10, 0.98, 0.85);
                    vec3 meteorTailColor = vec3(0.55, 0.78, 1.05);
                    vec3 meteorColor = mix(meteorHeadColor, meteorTailColor, tailMix);
                    meteorAdd += meteorColor * intensity * 0.42;

                    starBloom = max(starBloom, intensity * 0.16);
                }
            }
        }
    }

    col += constellationColor * constellation;
    col += meteorAdd;

    float dust = fbm3(dir * 16.0 + vec3(0.0, t * 0.03, 0.0));
    col += mix(deepB, neonA, 0.08) * dust * bandMask * 0.32;

    float dither = hash12(gl_FragCoord.xy) - 0.5;
    col += dither * 0.002 * clamp(uDitherStrength, 0.0, 1.0);

    vec3 bloomBase = col;
    float brightness = dot(bloomBase, vec3(0.2126, 0.7152, 0.0722));
    float bloomMask = smoothstep(1.2, 2.2, brightness);
    bloomMask = clamp(bloomMask + bandMask * 0.15 + belt * 0.12 + starBloom * 0.75, 0.0, 1.0);

    FragColor = vec4(col, 1.0);
    BrightColor = vec4(bloomBase * bloomMask, 1.0);
}
