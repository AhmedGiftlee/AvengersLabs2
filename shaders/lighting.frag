#version 430 core
//this file decides the final color of each visible pixel on the room's objects.

out vec4 FragColor; //This is where the shader writes the final color for one pixel(RGB+transparency) and 1 is opaque

struct Material {//describe the object�s surface.
    sampler2D texture_diffuse1;//handle to the object's main color imag
    sampler2D texture_specular1;//tells the shader where shiny highlights should appear.
    float shininess;//number controlling the highlight's shape
};
//initialized in common.h if I remember correctly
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

//declares the information lighting.frag will receive
in vec3 FragPos;
in vec3 localPos;
in vec3 Normal;
in vec2 TexCoords;

//uniform is a value C++ sends to the shader, usually for the current frame or object 
uniform vec3 viewPos;//position of the camera in world space
uniform bool waitingRoom;
uniform bool windowMesh;//true if the object being drawn is the window mesh
uniform vec3 openingCenter; //position of the window in Scene 1 or vent in Scene 2.
uniform DirLight dirLight;
uniform PointLight pointLight;
uniform SpotLight spotLight;
uniform Material material;//object�s textures and shininess.

uniform vec3 objectTint;
//settings for making a lamp or bulb glow:
uniform vec3 emissionColor;
uniform vec3 emissionPosition;
uniform float emissionRadius;

uniform int cutawayMode; //tells the shader which piece to hide in room, if any. 0 = none, 1 = ceiling, 2 = back wall, 3 = front wall
uniform float cutawayLimit;//number marking the boundary where the shader stops drawing the roof or wall


vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir); //view dir is camera direction
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir);//fragPos is the position in the room of the surface point whose pixel is being shaded
vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir);

//window-shaped mask: it checks whether a ray from a room surface would line up with one of the three glass panes.
float paneLight(vec2 yz)//yz is the point's two coordinates on the window plane.
{
    float z = min(abs(yz.y), abs(abs(yz.y) - 6.0)); //Find which pane the point is closest to. The panes are spaced 6 units apart.
    return 1.0 - smoothstep(0.0, 0.12, max(abs(yz.x) - 0.84, z - 1.41)); //returns a light amount for the point being checked: 1.0 = fully lit, 0.0 = fully blocked by a pane, and a smooth transition in between.
}//reminder: scene 2 is diff., it checks a rectangular area around the vent and adds a stripe pattern for its grille.


//runs for each visible surface point and decides that point�s final color. It has three main jobs: hide surfaces for cutaway views, draw a special moon and sky effect on the window, and calculate lighting and glow for other objects.
void main()
{
    //Hide parts of the room for fixed camera views
    if (cutawayMode == 1 && FragPos.y > cutawayLimit && abs(normalize(Normal).y) > 0.65)
        discard;
    if (cutawayMode == 2 && FragPos.z > cutawayLimit && abs(normalize(Normal).z) > 0.65)
        discard;
    if (cutawayMode == 3 && FragPos.x > cutawayLimit && abs(normalize(Normal).y) < 0.65)
        discard;

    //Prepare directions used by the light calculations
    vec3 norm = normalize(Normal);//Make the surface direction a standard length, the lighting calculations need this to check how the surface faces the light.
    vec3 viewDir = normalize(viewPos - FragPos);//Find  direction from this surface point toward the camera as this helps calculate shiny highlights
    
    //Draw a special moon and sky effect on the window
    if (windowMesh && abs(localPos.x + 0.00064) < 0.001 && abs(norm.x) > 0.9) {
        float angle = length(viewDir - normalize(dirLight.direction));//angle between the camera and the moon direction
        float moon = 1.0 - smoothstep(0.060, 0.065, angle);//makes a bright spot for the moon
        float halo = 0.38 * exp(-7.0 * angle);//makes a softer, dimmer glow around that spot.
        float sky = mix(0.24, 0.065, smoothstep(-0.9, 0.9, localPos.y));//makes the sky color fade from blue to dark blue as you look higher up the window.

        vec3 nightSky = vec3(0.41, 0.72, 1.36) * sky;//color set blue rgb
        FragColor = vec4(nightSky + dirLight.diffuse * (halo + moon * 0.75), 1.0);//the value at the very beginning
        return;
    }
    //finish the color calculation for a regular object:
    vec3 result = CalcDirLight(dirLight, norm, viewDir);
    result += CalcPointLight(pointLight, norm, FragPos, viewDir);
    result += CalcSpotLight(spotLight, norm, FragPos, viewDir);

    float emissionMask = 1.0;//Start with the object�s glow fully visible
    if (emissionRadius > 0.0) {
        float distanceToSource = length(FragPos - emissionPosition);
        emissionMask = 1.0 - smoothstep(emissionRadius * 0.35, emissionRadius, distanceToSource);
    }

    vec3 glow = emissionColor * emissionMask;//glow's color and strength

    //Scene 2: if this object has a glow color, tint that glow using the object texture.
    if (!waitingRoom && any(greaterThan(emissionColor, vec3(0.0))))
        glow *= texture(material.texture_diffuse1, TexCoords).rgb;
    FragColor = vec4(result * objectTint + glow, 1.0);// final color
}

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir)
{
    vec3 lightDir = normalize(-light.direction);//stored direction says which way the rays travel. The minus sign reverses it so the shader can compare it with the surface direction.
    float diff = max(dot(normal, lightDir), 0.0);//Check whether the surface faces the light
    //Check whether the reflected light points toward the camera
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);

    //read this surface point's main texture color and shiny-highlight texture
    vec3 tex = vec3(texture(material.texture_diffuse1, TexCoords));
    vec3 spMap = vec3(texture(material.texture_specular1, TexCoords));

    //Calculate the three parts background light, light on a facing surface, and shiny highlight.
    vec3 ambient = light.ambient * tex;
    vec3 diffuse = light.diffuse * diff * tex;
    vec3 specular = light.specular * spec * spMap;

    //Limit the direct light to the opening
    float travel = (openingCenter.x - FragPos.x) / lightDir.x;
    vec3 hit = FragPos + travel * lightDir - openingCenter;
    //Working out where the light ray lines up with the window or vent, hit is that location measured from the opening's center.

    float exposure;

    if (waitingRoom) {
        exposure = paneLight(hit.yz);
    } else {

        vec3 offset = FragPos - openingCenter;//offset is the surface point's position relative to the vent's center
        //Check whether the point is right at the vent opening. The three numbers define a small area around it.
        if (offset.x < 0.012 && abs(offset.y) < 0.14 && abs(offset.z) < 0.185)
            return light.diffuse * 0.46 * (1.0 - smoothstep(-0.01, 0.012, offset.x));//give it some direct light and fade that light smoothly across the vent surface.

        float vent = 1.0 - smoothstep(0.0, 0.032, max(abs(hit.y) - 0.14, abs(hit.z) - 0.185));
        float slats = smoothstep(0.0, 0.55, abs(sin(hit.y * 100.0)));
        exposure = vent * (0.18 + 2.2 * slats);
    }
    return ambient + (diffuse + specular) * exposure;
}

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir)
{
    // Find the direction from this surface point to the bulb
    vec3 lightDir = normalize(light.position - fragPos);
    float diff = max(dot(normal, lightDir), 0.0);

    // Calculate the shiny highlight seen by the camera
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);

    // Reduce the bulb's light as the surface gets farther away
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    // Read the object's color and shine textures
    vec3 tex = vec3(texture(material.texture_diffuse1, TexCoords));
    vec3 spMap = vec3(texture(material.texture_specular1, TexCoords));

    // Calculate background light, direct light and highlight
    vec3 ambient = light.ambient * tex;
    vec3 diffuse = light.diffuse * diff * tex;
    vec3 specular = light.specular * spec * spMap;

    float nearby = 1.0 - smoothstep(3.25, 6.5, distance); // Fade direct light across the room
    return (ambient + (diffuse + specular) * nearby) * attenuation;
}

vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir)
{
    // Find the direction from this surface point to the spotlight
    vec3 lightDir = normalize(light.position - fragPos);
    float diff = max(dot(normal, lightDir), 0.0);

    // Calculate the shiny highlight seen by the camera
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);

    // Calculate distance fade and alignment with the spotlight beam
    float distance = length(light.position - fragPos);//distance from the spotlight to the surface point
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));//attenuation is a number that fades the light as the surface point gets farther
    float theta = dot(lightDir, normalize(-light.direction));//theta is a number that measures how well the surface point lines up with the spotlight's beam
    float epsilon = light.cutOff - light.outerCutOff;//epsilon is a number that measures how wide the beam's edge is

    float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0); // Fade at the beam's edge

    // Read the object's color and shine textures
    vec3 tex = vec3(texture(material.texture_diffuse1, TexCoords));
    vec3 spMap = vec3(texture(material.texture_specular1, TexCoords));

    // Calculate and fade the three light parts
    vec3 ambient = light.ambient * tex;
    vec3 diffuse = light.diffuse * diff * tex;
    vec3 specular = light.specular * spec * spMap;
    ambient *= attenuation * intensity;
    diffuse *= attenuation * intensity;
    specular *= attenuation * intensity;

    return ambient + diffuse + specular;
}
