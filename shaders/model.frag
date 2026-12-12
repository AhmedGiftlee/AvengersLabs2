#version 430 core
// [PROPS] [COMPUTER] Unlit shader (monitor screen glows): texture * objectTint.
in vec2 TexCoords;
out vec4 FragColor;

// Mesh::Draw binds samplers as material.texture_diffuseN / material.texture_specularN.
struct Material {
    sampler2D texture_diffuse1;
};
uniform Material material;

// Per-object tint from SceneObject::animColor. Default (1,1,1) = unchanged texture.
uniform vec3 objectTint;

void main()
{
    vec4 tex = texture(material.texture_diffuse1, TexCoords);
    FragColor = vec4(tex.rgb * objectTint, tex.a);
}
