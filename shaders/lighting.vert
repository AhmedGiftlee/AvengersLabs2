#version 430 core
// [LIGHT] [DRAW] Vertex shader for the lit scene (position, normal, UV).
// Foundation lighting vertex shader adapted from Lab 5 multiple-lights example.
// File-based loading (Lab 4 Shader convention), not inline strings (Lab 5).
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;

out vec3 FragPos;
out vec3 localPos;
out vec3 Normal;
out vec2 TexCoords;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    localPos = aPos;
    // Normal matrix: corrects normals under non-uniform scale.
    Normal = mat3(transpose(inverse(model))) * aNormal;
    TexCoords = aTexCoords;
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
