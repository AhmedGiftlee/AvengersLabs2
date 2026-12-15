#ifndef MESH_H  // Read these definitions only once per C++ source file.
#define MESH_H  // Remember that this header has already been included.

#include <glad/glad.h>  // Access OpenGL functions loaded after the window is ready.
#include <glm/glm.hpp>  // Use GLM vectors for positions, directions and RGB colours.

#include <string>  // Store object names and asset paths as text.
#include <vector>  // Keep a growable list of records.

#include "shader.h"  // Send named values to the active OpenGL shader.
#include "FallbackTextures.h"  // Supply replacement images when material maps are unavailable.

// One vertex: position + normal (for lighting later) + texture coordinates.
// This struct's layout IS the vertex layout the GPU reads, so its field
// order must match the glVertexAttribPointer calls in setupMesh() below.
struct Vertex {  // One triangle corner carries three attributes for lighting.vert.
    glm::vec3 Position;  // Coordinates before the object's model matrix is applied.
    glm::vec3 Normal;  // Surface direction used for diffuse light and highlights.
    glm::vec2 TexCoords;  // Horizontal and vertical image coordinates.
};

// One loaded texture. 'path' is kept so Model can recognize "we already
// loaded this exact file" and reuse it instead of loading it twice.
struct Texture {  // A material can reference more than one image.
    unsigned int id;  // OpenGL handle identifying the image on the GPU.
    std::string type; // "texture_diffuse" or "texture_specular" | Select the diffuse or specular sampler by this label.
    std::string path;  // Remember the source for caching or placeholder replacement.
};

// A Mesh is one drawable piece of a model: its own vertices, indices, and
// the textures that go with it. A Model is just a collection of these.
class Mesh {  // Manage one group of indexed triangles and its material.
public:  // Other project files can access the following members.
    std::vector<Vertex>       vertices;  // CPU copy of the corners that Scene2 can modify.
    std::vector<unsigned int> indices;  // Each group of three indices identifies a triangle.
    std::vector<Texture>      textures;  // The images to bind before drawing this surface.
    unsigned int VAO;  // Remember the attribute layout and the index buffer.

    // Store the mesh data, then create the GPU buffers and vertex layout.
    Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices, std::vector<Texture> textures)
        : vertices(std::move(vertices)), indices(std::move(indices)), textures(std::move(textures))
    {
        setupMesh();
    }

    // Upload edited CPU vertices again; Scene 2 uses this after resizing room geometry.
    void updateVertexData()
    {
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, vertices.size() * sizeof(Vertex), vertices.data());
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    // Bind this mesh's images and draw its indexed triangles.
    void Draw(Shader& shader)
    {
        unsigned int diffuseId = 0;
        unsigned int specularId = 0;

        for (const Texture& texture : textures) {
            if (texture.type == "texture_diffuse" && diffuseId == 0)
                diffuseId = texture.id;
            else if (texture.type == "texture_specular" && specularId == 0)
                specularId = texture.id;
        }

        if (diffuseId == 0)
            diffuseId = FallbackTextures::missingDiffuse();
        if (specularId == 0)
            specularId = FallbackTextures::defaultSpecular();

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, diffuseId);
        shader.setInt("material.texture_diffuse1", 0);

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, specularId);
        shader.setInt("material.texture_specular1", 1);

        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, (unsigned int)indices.size(), GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE0);
    }

private:
    unsigned int VBO, EBO;

    // Create GPU buffers and tell OpenGL where each vertex attribute is stored.
    void setupMesh()
    {
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Position));

        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));

        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));

        glBindVertexArray(0);
    }
};
#endif
