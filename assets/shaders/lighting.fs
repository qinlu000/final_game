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

// Function Prototypes
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir);
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir);
vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir);

void main()
{
    // Properties
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    
    // Base Color & Neon Logic
    vec3 baseCol = objectColor;
    float emission = 0.0;
    
    if (isFloor) {
        float gridSize = 1.0;
        float lineWidth = 0.05;
        vec2 grid = fract((FragPos.xz + vec2(time * 0.5, time * 0.2)) / gridSize);
        float line = lineWidth / gridSize;
        
        if (grid.x < line || grid.x > 1.0 - line || grid.y < line || grid.y > 1.0 - line) {
            baseCol = vec3(0.0, 0.8, 1.0); // Cyan Grid Lines
            emission = 1.0 + 0.2 * sin(time * 2.0 + FragPos.x * 0.5 + FragPos.z * 0.5);
        } else {
            baseCol = vec3(0.05, 0.05, 0.1); // Dark Blue Floor
        }
    } else {
        // Tank / Objects: small emission to be visible in dark
        emission = 0.1;
    }

    // Phase 1: Directional Light
    vec3 result = CalcDirLight(dirLight, norm, viewDir);
    
    // Phase 2: Point Lights (Projectiles)
    for(int i = 0; i < activePointLights; i++)
        result += CalcPointLight(pointLights[i], norm, FragPos, viewDir);    
        
    // Phase 3: Spot Light (Flashlight)
    result += CalcSpotLight(spotLight, norm, FragPos, viewDir);    
    
    // Apply Base Material Color
    result *= baseCol;
    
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
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir)
{
    vec3 lightDir = normalize(-light.direction);
    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    // specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0); // Material shininess = 32
    // combine results
    vec3 ambient = light.ambient;
    vec3 diffuse = light.diffuse * diff;
    vec3 specular = light.specular * spec;
    return (ambient + diffuse + specular);
}

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir)
{
    vec3 lightDir = normalize(light.position - fragPos);
    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    // specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    // attenuation
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));    
    // combine results
    vec3 ambient = light.ambient * attenuation;
    vec3 diffuse = light.diffuse * diff * attenuation;
    vec3 specular = light.specular * spec * attenuation;
    return (ambient + diffuse + specular);
}

vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir)
{
    vec3 lightDir = normalize(light.position - fragPos);
    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    // specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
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
    return (ambient + diffuse + specular);
}
