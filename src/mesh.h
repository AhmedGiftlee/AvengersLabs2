// ====================================================================================
//  mesh.h  —  ONE DRAWABLE MESH (Lab 4 template)  [MODEL] [DRAW] VAO/VBO/EBO + texture binding
// ====================================================================================
#ifndef MESH_H
#define MESH_H

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <string>
#include <vector>

#include "shader.h"
#include "FallbackTextures.h"

// One vertex: position + normal (for lighting later) + texture coordinates.
// This struct's layout IS the vertex layout the GPU reads, so its field
// order must match the glVertexAttribPointer calls in setupMesh() below.
struct Vertex {
    glm::vec3 Position;
    glm::vec3 Normal;
    glm::vec2 TexCoords;
};

// One loaded texture. `path` is kept so Model can recognize "we already
// loaded this exact file" and reuse it instead of loading it twice.
struct Texture {
    unsigned int id;
    std::string type; // "texture_diffuse" or "texture_specular"
    std::string path;
};

// A Mesh is one drawable piece of a model: its own vertices, indices, and
// the textures that go with it. A Model is just a collection of these.
class Mesh {
public:
    std::vector<Vertex>       vertices;
    std::vector<unsigned int> indices;
    std::vector<Texture>      textures;
    unsigned int VAO;

    Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices, std::vector<Texture> textures)
        : vertices(std::move(vertices)), indices(std::move(indices)), textures(std::move(textures))
    {
        setupMesh();
    }

    void updateVertexData()
    {
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, vertices.size() * sizeof(Vertex), vertices.data());
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }

    // Binds diffuse on unit 0 and specular on unit 1 (independent samplers).
    // Law mafeesh diffuse map, bnbind magenta. Law mafeesh specular, bnbind gray default.
    // Fallbacks are shared once ? never created every frame.
    void Draw(Shader& shader)
    {
        unsigned int diffuseId = 0;
        unsigned int specularId = 0;

        for (const Texture& t : textures) {
            if (t.type == "texture_diffuse" && diffuseId == 0)
                diffuseId = t.id;
            else if (t.type == "texture_specular" && specularId == 0)
                specularId = t.id;
        }

        // Explicit fallbacks so diffuse never accidentally samples a specular bind.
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

        // Unbind so the next mesh cannot inherit these units.
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE0);
    }

private:
    unsigned int VBO, EBO;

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
