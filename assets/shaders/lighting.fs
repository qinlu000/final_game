#version 330 core
layout (location = 0) out vec4 FragColor;
layout (location = 1) out vec4 BrightColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

uniform vec3 viewPos;
uniform vec3 objectColor;
uniform bool isFloor;
uniform float time;
uniform float emissiveBoost;

struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct PointLight {
    vec3 position;
    float constant;
    float linear;
    float quadratic;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct SpotLight {
    vec3 position;
    vec3 direction;
    float cutOff;
    float outerCutOff;
    float constant;
    float linear;
    float quadratic;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

#define NR_POINT_LIGHTS 16

uniform DirLight dirLight;
uniform PointLight pointLights[NR_POINT_LIGHTS];
uniform SpotLight spotLight;
uniform int activePointLights; // How many bullets are active
uniform sampler2D dirShadowMap;
uniform sampler2D spotShadowMap;
uniform mat4 dirLightSpaceMatrix;
uniform mat4 spotLightSpaceMatrix;
uniform bool enableDirShadow;
uniform bool enableSpotShadow;
uniform sampler2D diffuseMap;
uniform bool useTexture;
uniform vec2 texScale;
uniform float materialSpecular;
uniform float materialShininess;

// Function Prototypes
float SampleShadow(sampler2D shadowMap, vec4 fragPosLightSpace, float bias);
void CalcDirLight(DirLight light, vec3 normal, vec3 viewDir, float shadow, float shininess, out vec3 diffuseOut, out vec3 specOut);
void CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir, float shininess, out vec3 diffuseOut, out vec3 specOut);
void CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir, float shadow, float shininess, out vec3 diffuseOut, out vec3 specOut);

void main()
{
    // Properties
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    
    // Base Color & Neon Logic
    vec3 baseCol = objectColor;
    float emission = 0.0;
    
    if (isFloor) {
        vec3 baseTex = vec3(0.07, 0.08, 0.12);
        if (useTexture) {
            baseTex = texture(diffuseMap, TexCoords * 2.0).rgb;
        }

        float gridScale = 1.25;
        float lineWidth = 0.035;
        vec2 gridUV = (FragPos.xz + vec2(time * 0.6, time * 0.25)) / gridScale;
        vec2 grid = abs(fract(gridUV) - 0.5);
        vec2 aa = fwidth(grid);
        float lineX = smoothstep(lineWidth + aa.x, lineWidth - aa.x, grid.x);
        float lineY = smoothstep(lineWidth + aa.y, lineWidth - aa.y, grid.y);
        float gridMask = clamp(lineX + lineY, 0.0, 1.0);

        float flow = 0.5 + 0.5 * sin(time * 2.0 + (FragPos.x + FragPos.z) * 0.4);
        vec3 gridColor = mix(vec3(0.0, 0.9, 1.0), vec3(0.8, 0.2, 1.0), flow);

        baseCol = baseTex * 0.6;
        emission = 0.15 + gridMask * (1.2 + 0.6 * flow);
        baseCol = mix(baseCol, gridColor, gridMask * 0.7);
    } else {
        // Tank / Objects: lift dark colors a bit to avoid crushing to black
        float baseMax = max(max(baseCol.r, baseCol.g), baseCol.b);
        if (baseMax < 0.12) {
            baseCol *= (0.12 / max(baseMax, 0.001));
        }
        emission = 0.18;
    }

    if (useTexture) {
        vec3 texColor = texture(diffuseMap, TexCoords * texScale).rgb;
        baseCol *= texColor;
    }

    vec3 diffAccum = vec3(0.0);
    vec3 specAccum = vec3(0.0);

    // Phase 1: Directional Light + Shadow
    vec3 dirLightDir = normalize(-dirLight.direction);
    float dirShadow = 0.0;
    if (enableDirShadow) {
        float dirBias = max(0.0018 * (1.0 - dot(norm, dirLightDir)), 0.00035);
        dirShadow = SampleShadow(dirShadowMap, dirLightSpaceMatrix * vec4(FragPos, 1.0), dirBias);
    }
    vec3 dirDiff = vec3(0.0);
    vec3 dirSpec = vec3(0.0);
    CalcDirLight(dirLight, norm, viewDir, dirShadow, materialShininess, dirDiff, dirSpec);
    diffAccum += dirDiff;
    specAccum += dirSpec;
    
    // Phase 2: Point Lights (Projectiles)
    for(int i = 0; i < activePointLights; i++) {
        vec3 plDiff = vec3(0.0);
        vec3 plSpec = vec3(0.0);
        CalcPointLight(pointLights[i], norm, FragPos, viewDir, materialShininess, plDiff, plSpec);
        diffAccum += plDiff;
        specAccum += plSpec;
    }
        
    // Phase 3: Spot Light (Flashlight) + Shadow
    vec3 spotLightDir = normalize(spotLight.position - FragPos);
    float spotShadow = 0.0;
    if (enableSpotShadow) {
        float spotBias = max(0.0022 * (1.0 - dot(norm, spotLightDir)), 0.0006);
        spotShadow = SampleShadow(spotShadowMap, spotLightSpaceMatrix * vec4(FragPos, 1.0), spotBias);
    }
    vec3 spotDiff = vec3(0.0);
    vec3 spotSpec = vec3(0.0);
    CalcSpotLight(spotLight, norm, FragPos, viewDir, spotShadow, materialShininess, spotDiff, spotSpec);
    diffAccum += spotDiff;
    specAccum += spotSpec;
    
    // Apply base color to diffuse only; keep specular untinted
    vec3 result = diffAccum * baseCol + specAccum * materialSpecular;
    
    // Fresnel edge highlight for neon feel
    float fresnel = pow(1.0 - max(dot(norm, viewDir), 0.0), 3.0);
    float glow = emission + emissiveBoost + fresnel * 0.6;
    result += baseCol * glow;
    
    FragColor = vec4(result, 1.0);
    
    // Check whether fragment output is higher than threshold, if so output as brightness color
    float brightness = dot(result, vec3(0.2126, 0.7152, 0.0722));
    if(brightness > 1.0 || emission > 0.5)
        BrightColor = vec4(result, 1.0);
    else
        BrightColor = vec4(0.0, 0.0, 0.0, 1.0);
}

// --------------------------------------------------------
float SampleShadow(sampler2D shadowMap, vec4 fragPosLightSpace, float bias)
{
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;
    if (projCoords.z > 1.0)
        return 0.0;
    if (projCoords.x < 0.0 || projCoords.x > 1.0 || projCoords.y < 0.0 || projCoords.y > 1.0)
        return 0.0;

    vec2 texelSize = 1.0 / textureSize(shadowMap, 0);
    float shadow = 0.0;
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float pcfDepth = texture(shadowMap, projCoords.xy + vec2(x, y) * texelSize).r;
            shadow += (projCoords.z - bias > pcfDepth) ? 1.0 : 0.0;
        }
    }
    shadow /= 9.0;
    return shadow;
}

void CalcDirLight(DirLight light, vec3 normal, vec3 viewDir, float shadow, float shininess, out vec3 diffuseOut, out vec3 specOut)
{
    vec3 lightDir = normalize(-light.direction);
    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    // specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);
    // combine results
    vec3 ambient = light.ambient;
    vec3 diffuse = light.diffuse * diff;
    vec3 specular = light.specular * spec;
    diffuseOut = ambient + (1.0 - shadow) * diffuse;
    specOut = (1.0 - shadow) * specular;
}

void CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir, float shininess, out vec3 diffuseOut, out vec3 specOut)
{
    vec3 lightDir = normalize(light.position - fragPos);
    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    // specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);
    // attenuation
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));    
    // combine results
    vec3 ambient = light.ambient * attenuation;
    vec3 diffuse = light.diffuse * diff * attenuation;
    vec3 specular = light.specular * spec * attenuation;
    diffuseOut = ambient + diffuse;
    specOut = specular;
}

void CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir, float shadow, float shininess, out vec3 diffuseOut, out vec3 specOut)
{
    vec3 lightDir = normalize(light.position - fragPos);
    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    // specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);
    // attenuation
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));    
    // spotlight intensity
    float theta = dot(lightDir, normalize(-light.direction)); 
    float epsilon = light.cutOff - light.outerCutOff;
    float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);
    // combine results
    vec3 ambient = light.ambient * attenuation * intensity;
    vec3 diffuse = light.diffuse * diff * attenuation * intensity;
    vec3 specular = light.specular * spec * attenuation * intensity;
    diffuseOut = ambient + (1.0 - shadow) * diffuse;
    specOut = (1.0 - shadow) * specular;
}
