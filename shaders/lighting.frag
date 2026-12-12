#version 430 core
// ====================================================================================
//  lighting.frag  —  [LIGHT] Phong lighting: directional + point + spot, textures, tint
//  [HORROR] colours come from Lighting.cpp   [CAMERA] cutaway discards walls in Top/Front/Side
// ====================================================================================
// Foundation lighting fragment shader.
// Combines Lab 5 CalcDirLight / CalcPointLight / CalcSpotLight with Lab 4 Mesh
// sampler naming (material.texture_diffuse1 / material.texture_specular1).
// Mohamed owns the final lighting polish; this is the agreed sampler contract.

out vec4 FragColor;

struct Material {
    sampler2D texture_diffuse1;
    sampler2D texture_specular1;
    float shininess;
};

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

in vec3 FragPos;
in vec3 localPos;
in vec3 Normal;
in vec2 TexCoords;

uniform vec3 viewPos;
uniform bool waitingRoom;
uniform bool windowMesh;
uniform vec3 openingCenter;
uniform DirLight dirLight;
uniform PointLight pointLight;
uniform SpotLight spotLight;
uniform Material material;
// Per-object tint from SceneObject::animColor (default 1,1,1).
uniform vec3 objectTint;
uniform vec3 emissionColor;
uniform vec3 emissionPosition;
uniform float emissionRadius;
// 0 = normal, 1 = roof, 2 = +Z wall, 3 = +X wall.
// Applied only to the named room shell objects by main.cpp.
uniform int cutawayMode;
uniform float cutawayLimit;

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir);
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir);
vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir);

// The three glass panes are 6 units apart in the waiting-room model.
float paneLight(vec2 yz)
{
    float z = min(abs(yz.y), abs(abs(yz.y) - 6.0));
    return 1.0 - smoothstep(0.0, 0.12, max(abs(yz.x) - 0.84, z - 1.41));
}

void main()
{
    // Hena bn5afi el surface elly oddam el fixed camera, bas fel room shell.
    // Normal check keeps the floor and near-wall horizontal furnishings visible.
    if (cutawayMode == 1 && FragPos.y > cutawayLimit && abs(normalize(Normal).y) > 0.65)
        discard;
    if (cutawayMode == 2 && FragPos.z > cutawayLimit && abs(normalize(Normal).z) > 0.65)
        discard;
    if (cutawayMode == 3 && FragPos.x > cutawayLimit && abs(normalize(Normal).y) < 0.65)
        discard;
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);

    // Draw the night sky on the glass and keep the wooden frame textured.
    if (windowMesh && abs(localPos.x + 0.00064) < 0.001 && abs(norm.x) > 0.9) {
        float angle = length(viewDir - normalize(dirLight.direction));
        float moon = 1.0 - smoothstep(0.060, 0.065, angle);
        float halo = 0.38 * exp(-7.0 * angle);
        float sky = mix(0.24, 0.065, smoothstep(-0.9, 0.9, localPos.y));
        // Keep the sky steady while the moon and its halo respond to L.
        vec3 nightSky = vec3(0.41, 0.72, 1.36) * sky;
        FragColor = vec4(nightSky + dirLight.diffuse * (halo + moon * 0.75), 1.0);
        return;
    }

    vec3 result = CalcDirLight(dirLight, norm, viewDir);
    result += CalcPointLight(pointLight, norm, FragPos, viewDir);
    result += CalcSpotLight(spotLight, norm, FragPos, viewDir);

    // The tube has its own mesh, while round bulbs use a small glowing area.
    float emissionMask = 1.0;
    if (emissionRadius > 0.0) {
        float distanceToSource = length(FragPos - emissionPosition);
        emissionMask = 1.0 - smoothstep(emissionRadius * 0.35, emissionRadius, distanceToSource);
    }
    // Let the frosted glass soften the glow of the two Dr Room lamps.
    vec3 glow = emissionColor * emissionMask;
    if (!waitingRoom && any(greaterThan(emissionColor, vec3(0.0))))
        glow *= texture(material.texture_diffuse1, TexCoords).rgb;
    FragColor = vec4(result * objectTint + glow, 1.0);
}

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir)
{
    vec3 lightDir = normalize(-light.direction);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    vec3 tex = vec3(texture(material.texture_diffuse1, TexCoords));
    vec3 spMap = vec3(texture(material.texture_specular1, TexCoords));
    vec3 ambient = light.ambient * tex;
    vec3 diffuse = light.diffuse * diff * tex;
    vec3 specular = light.specular * spec * spMap;
    // Trace parallel rays back to the window or vent on the side wall.
    float travel = (openingCenter.x - FragPos.x) / lightDir.x;
    vec3 hit = FragPos + travel * lightDir - openingCenter;
    float exposure;
    if (waitingRoom) {
        exposure = paneLight(hit.yz);
    } else {
        // Light the opening behind the grille and project the slats onto the floor.
        vec3 offset = FragPos - openingCenter;
        if (offset.x < 0.012 && abs(offset.y) < 0.14 && abs(offset.z) < 0.185)
            return light.diffuse * 0.46 * (1.0 - smoothstep(-0.01, 0.012, offset.x));
        float vent = 1.0 - smoothstep(0.0, 0.032, max(abs(hit.y) - 0.14, abs(hit.z) - 0.185));
        float slats = smoothstep(0.0, 0.55, abs(sin(hit.y * 100.0)));
        exposure = vent * (0.18 + 2.2 * slats);
    }
    return ambient + (diffuse + specular) * exposure;
}

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir)
{
    vec3 lightDir = normalize(light.position - fragPos);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));
    vec3 tex = vec3(texture(material.texture_diffuse1, TexCoords));
    vec3 spMap = vec3(texture(material.texture_specular1, TexCoords));
    vec3 ambient = light.ambient * tex;
    vec3 diffuse = light.diffuse * diff * tex;
    vec3 specular = light.specular * spec * spMap;
    // Fade the direct light out before it reaches the far side of the room.
    float nearby = 1.0 - smoothstep(3.25, 6.5, distance);
    return (ambient + (diffuse + specular) * nearby) * attenuation;
}

vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir)
{
    vec3 lightDir = normalize(light.position - fragPos);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));
    float theta = dot(lightDir, normalize(-light.direction));
    float epsilon = light.cutOff - light.outerCutOff;
    float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);
    vec3 tex = vec3(texture(material.texture_diffuse1, TexCoords));
    vec3 spMap = vec3(texture(material.texture_specular1, TexCoords));
    vec3 ambient = light.ambient * tex;
    vec3 diffuse = light.diffuse * diff * tex;
    vec3 specular = light.specular * spec * spMap;
    ambient *= attenuation * intensity;
    diffuse *= attenuation * intensity;
    specular *= attenuation * intensity;
    return ambient + diffuse + specular;
}
