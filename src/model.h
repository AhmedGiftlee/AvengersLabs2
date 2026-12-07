#ifndef MODEL_H
#define MODEL_H

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

// stb_image.h is a single-header image loader. Its implementation is compiled
// exactly ONCE in stb_image_impl.cpp (STB_IMAGE_IMPLEMENTATION). Do NOT define
// that macro here or you will get LNK2005 duplicate-symbol linker errors.
#include "stb_image.h"

#include "mesh.h"
#include "shader.h"
#include "FallbackTextures.h"

#include <algorithm>
#include <string>
#include <vector>
#include <iostream>
#include <cstring>

// typeName selects the failure fallback: specular ? gray default; diffuse ? magenta.
unsigned int TextureFromFile(const char* path, const std::string& directory,
                             const std::string& typeName);

// Model: runs Assimp on a file (.obj, .fbx, .gltf, .dae, ...), walks the scene's node tree, and turns every piece of geometry it finds into a Mesh.
class Model {
public:
    std::vector<Texture> textures_loaded; // cache: don't load the same file twice
    std::vector<Mesh>    meshes;
    std::string directory;

    Model(const std::string& path)
    {
        loadModel(path);
    }

    void Draw(Shader& shader)
    {
        for (unsigned int i = 0; i < meshes.size(); i++)
            meshes[i].Draw(shader);
    }

private:
    static unsigned int createDiffuseColorTexture(const aiColor3D& color)
    {
        const auto toByte = [](float component) {
            return static_cast<unsigned char>(
                std::clamp(component, 0.0f, 1.0f) * 255.0f + 0.5f);
        };
        unsigned char pixel[] = {
            toByte(color.r), toByte(color.g), toByte(color.b), 255
        };

        unsigned int textureID = 0;
        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);
        // Hena bn3mel 1x1 texture be Kd law el material mafesh diffuse map.
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA,
                     GL_UNSIGNED_BYTE, pixel);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glBindTexture(GL_TEXTURE_2D, 0);
        return textureID;
    }

    void loadModel(const std::string& path)
    {
        Assimp::Importer importer;
        // Assimp triangulates, flips UVs, generates missing normals, and bakes node transforms.
        const aiScene* scene = importer.ReadFile(path,
            aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_GenNormals |
            aiProcess_PreTransformVertices);

        if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
        {
            std::cerr << "ERROR::ASSIMP:: " << importer.GetErrorString() << std::endl;
            return;
        }
        // Windows paths may use '\', so accept both separators.
        directory = path.substr(0, path.find_last_of("/\\"));

        processNode(scene->mRootNode, scene);
    }

    // Assimp applies node transforms before this function gathers the static meshes.
    void processNode(aiNode* node, const aiScene* scene)
    {
        for (unsigned int i = 0; i < node->mNumMeshes; i++)
        {
            aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
            meshes.push_back(processMesh(mesh, scene));
        }
        for (unsigned int i = 0; i < node->mNumChildren; i++)
            processNode(node->mChildren[i], scene);
    }

    // Converts one aiMesh (Assimp's format) into our own Vertex/index/Texture
    // vectors, which is what our Mesh class (and our VAO layout) expects.
    Mesh processMesh(aiMesh* mesh, const aiScene* scene)
    {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;
        std::vector<Texture> textures;

        for (unsigned int i = 0; i < mesh->mNumVertices; i++)
        {
            Vertex vertex;
            vertex.Position = glm::vec3(mesh->mVertices[i].x, mesh->mVertices[i].y, mesh->mVertices[i].z);

            if (mesh->HasNormals())
                vertex.Normal = glm::vec3(mesh->mNormals[i].x, mesh->mNormals[i].y, mesh->mNormals[i].z);
            else
                vertex.Normal = glm::vec3(0.0f, 1.0f, 0.0f);

            // Assimp supports up to 8 sets of texture coordinates per vertex;
            // we only ever use the first set (mTextureCoords[0]).
            if (mesh->mTextureCoords[0])
                vertex.TexCoords = glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y);
            else
                vertex.TexCoords = glm::vec2(0.0f, 0.0f);

            vertices.push_back(vertex);
        }

        // Assimp groups indices into "faces" (each a triangle, after
        // aiProcess_Triangulate); flatten them into one plain index list.
        for (unsigned int i = 0; i < mesh->mNumFaces; i++)
        {
            aiFace face = mesh->mFaces[i];
            for (unsigned int j = 0; j < face.mNumIndices; j++)
                indices.push_back(face.mIndices[j]);
        }

        if (mesh->mMaterialIndex >= 0)
        {
            aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];
            auto diffuseMaps = loadMaterialTextures(material, aiTextureType_DIFFUSE, "texture_diffuse");
            if (diffuseMaps.empty())
                diffuseMaps = loadMaterialTextures(material, aiTextureType_BASE_COLOR, "texture_diffuse");
            if (diffuseMaps.empty()) {
                aiColor3D diffuseColor(1.0f, 1.0f, 1.0f);
                if (material->Get(AI_MATKEY_COLOR_DIFFUSE, diffuseColor) != AI_SUCCESS) {
                    aiColor4D baseColor(1.0f, 1.0f, 1.0f, 1.0f);
                    if (material->Get(AI_MATKEY_BASE_COLOR, baseColor) == AI_SUCCESS)
                        diffuseColor = aiColor3D(baseColor.r, baseColor.g, baseColor.b);
                }
                textures.push_back(Texture{
                    createDiffuseColorTexture(diffuseColor),
                    "texture_diffuse",
                    "<material-diffuse-color>"
                });
            } else {
                textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());
            }
            auto specularMaps = loadMaterialTextures(material, aiTextureType_SPECULAR, "texture_specular");
            textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());
        }

        return Mesh(vertices, indices, textures);
    }

    std::vector<Texture> loadMaterialTextures(aiMaterial* mat, aiTextureType type, const std::string& typeName)
    {
        std::vector<Texture> textures;
        for (unsigned int i = 0; i < mat->GetTextureCount(type); i++)
        {
            aiString str;
            mat->GetTexture(type, i, &str);

            bool alreadyLoaded = false;
            for (unsigned int j = 0; j < textures_loaded.size(); j++)
            {
                if (std::strcmp(textures_loaded[j].path.c_str(), str.C_Str()) == 0)
                {
                    textures.push_back(textures_loaded[j]);
                    alreadyLoaded = true;
                    break;
                }
            }
            if (!alreadyLoaded)
            {
                Texture texture;
                // Pass typeName so a failed specular load does NOT return magenta diffuse.
                texture.id = TextureFromFile(str.C_Str(), directory, typeName);
                texture.type = typeName;
                texture.path = str.C_Str();
                textures.push_back(texture);
                textures_loaded.push_back(texture); // remember it for next time
            }
        }
        return textures;
    }
};

// Loads an image into a new GL texture. On failure returns a shared fallback:
//   texture_specular ? FallbackTextures::defaultSpecular() (gray)
//   otherwise        ? FallbackTextures::missingDiffuse() (magenta)
// Magenta diffuse does NOT satisfy the textured-model assignment requirement.
inline unsigned int TextureFromFile(const char* path, const std::string& directory,
                                    const std::string& typeName)
{
    std::string filename = directory + '/' + std::string(path);

    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    unsigned char* data = stbi_load(filename.c_str(), &width, &height, &nrComponents, 0);
    if (!data) {
        const std::string parentPrefix = "../";
        if (std::string(path).rfind(parentPrefix, 0) == 0) {
            const std::string fallbackFilename =
                directory + '/' + std::string(path).substr(parentPrefix.size());
            data = stbi_load(fallbackFilename.c_str(), &width, &height, &nrComponents, 0);
            if (data)
                filename = fallbackFilename;
        }
    }
    if (data)
    {
        GLenum format = GL_RGB;
        if (nrComponents == 1)      format = GL_RED;
        else if (nrComponents == 3) format = GL_RGB;
        else if (nrComponents == 4) format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        // Hena bn5aly OpenGL y2ra rows bta3et STB tightly packed, 3ashan ma y3mlsh overread.
        GLint previousUnpackAlignment = 4;
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousUnpackAlignment);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glPixelStorei(GL_UNPACK_ALIGNMENT, previousUnpackAlignment);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
        return textureID;
    }

    std::cerr << "Texture failed to load at path: " << filename
              << " (type=" << typeName << ")" << std::endl;
    stbi_image_free(data);
    glDeleteTextures(1, &textureID);

    // Specular fail ? gray default. Diffuse fail ? magenta. Reuse shared IDs (not per frame).
    if (typeName == "texture_specular") {
        const unsigned int spec = FallbackTextures::defaultSpecular();
        if (spec != 0) return spec;
    } else {
        const unsigned int diff = FallbackTextures::missingDiffuse();
        if (diff != 0) return diff;
    }

    // Last-resort local 1x1 if FallbackTextures::init() was not called yet.
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    if (typeName == "texture_specular") {
        unsigned char gray[] = { 32, 32, 32, 255 };
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, gray);
    } else {
        unsigned char magenta[] = { 255, 0, 255, 255 };
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, magenta);
    }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    return textureID;
}
#endif