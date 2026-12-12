// ====================================================================================
//  model.h  —  MODEL LOADING (Assimp, Lab 4 template)
//  [MODEL] loads .obj / .fbx / .glb, textures; materials with no image get a generated texture
//  (createDiffuseColorTexture) so every model is textured
// ====================================================================================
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
#include <cstddef>
#include <limits>
#include <memory>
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

    static bool loadNodeParts(const std::string& path,
                              std::vector<std::unique_ptr<Model>>& models,
                              std::vector<glm::vec3>& positions,
                              std::vector<std::string>& names)
    {
        models.clear();
        positions.clear();
        names.clear();

        Assimp::Importer importer;
        const aiScene* scene = importer.ReadFile(path,
            aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_GenNormals);
        if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode)
        {
            std::cerr << "ERROR::ASSIMP:: " << importer.GetErrorString() << std::endl;
            return false;
        }

        const std::string modelDirectory = path.substr(0, path.find_last_of("/\\"));
        std::vector<Texture> loadedTextures;
        aiMatrix4x4 identity;
        loadNodePartsRecursive(scene->mRootNode, scene, identity, modelDirectory,
                               loadedTextures, models, positions, names);
        return !models.empty();
    }

private:
    Model() = default;

    static unsigned int textureFromEmbedded(const aiTexture* texture)
    {
        unsigned char* imageData = nullptr;
        std::vector<unsigned char> uncompressedData;
        int width = 0;
        int height = 0;
        int components = 0;

        if (texture->mHeight == 0) {
            imageData = stbi_load_from_memory(
                reinterpret_cast<const stbi_uc*>(texture->pcData),
                static_cast<int>(texture->mWidth), &width, &height, &components, 0);
        } else {
            width = static_cast<int>(texture->mWidth);
            height = static_cast<int>(texture->mHeight);
            components = 4;
            uncompressedData.resize(static_cast<std::size_t>(width) * height * 4);
            for (int i = 0; i < width * height; ++i) {
                uncompressedData[i * 4 + 0] = texture->pcData[i].r;
                uncompressedData[i * 4 + 1] = texture->pcData[i].g;
                uncompressedData[i * 4 + 2] = texture->pcData[i].b;
                uncompressedData[i * 4 + 3] = texture->pcData[i].a;
            }
            imageData = uncompressedData.data();
        }

        if (!imageData || width < 1 || height < 1) {
            if (texture->mHeight == 0)
                stbi_image_free(imageData);
            return 0;
        }

        GLenum format = components == 4 ? GL_RGBA : GL_RGB;
        if (components == 1)
            format = GL_RED;
        else if (components == 2)
            format = GL_RG;

        unsigned int textureID = 0;
        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);
        GLint previousUnpackAlignment = 4;
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousUnpackAlignment);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format,
                     GL_UNSIGNED_BYTE, imageData);
        glPixelStorei(GL_UNPACK_ALIGNMENT, previousUnpackAlignment);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        if (texture->mHeight == 0)
            stbi_image_free(imageData);
        glBindTexture(GL_TEXTURE_2D, 0);
        return textureID;
    }

    static void loadNodePartsRecursive(aiNode* node, const aiScene* scene,
                                       const aiMatrix4x4& parentTransform,
                                       const std::string& modelDirectory,
                                       std::vector<Texture>& loadedTextures,
                                       std::vector<std::unique_ptr<Model>>& models,
                                       std::vector<glm::vec3>& positions,
                                       std::vector<std::string>& names)
    {
        const aiMatrix4x4 nodeTransform = parentTransform * node->mTransformation;
        if (node->mNumMeshes > 0)
        {
            std::unique_ptr<Model> model(new Model());
            model->directory = modelDirectory;
            model->textures_loaded = loadedTextures;

            glm::vec3 minimum(std::numeric_limits<float>::max());
            glm::vec3 maximum(std::numeric_limits<float>::lowest());
            for (unsigned int i = 0; i < node->mNumMeshes; ++i)
            {
                aiMesh* sourceMesh = scene->mMeshes[node->mMeshes[i]];
                Mesh mesh = model->processMesh(sourceMesh, scene, nodeTransform);
                for (const Vertex& vertex : mesh.vertices)
                {
                    minimum = glm::min(minimum, vertex.Position);
                    maximum = glm::max(maximum, vertex.Position);
                }
                model->meshes.push_back(std::move(mesh));
            }

            const glm::vec3 center = (minimum + maximum) * 0.5f;
            for (Mesh& mesh : model->meshes) {
                for (Vertex& vertex : mesh.vertices)
                    vertex.Position -= center;
                mesh.updateVertexData();
            }

            loadedTextures = model->textures_loaded;
            models.push_back(std::move(model));
            positions.push_back(center);
            names.push_back(node->mName.C_Str());
        }

        for (unsigned int i = 0; i < node->mNumChildren; ++i)
            loadNodePartsRecursive(node->mChildren[i], scene, nodeTransform,
                                   modelDirectory, loadedTextures, models,
                                   positions, names);
    }

    // Material with no image map: the PDF requires every model to be textured (flat
    // colours are not enough), so we generate a 64x64 texture in the material colour
    // with soft blotches + fine grain (like worn paint / plastic).
    static unsigned int createDiffuseColorTexture(const aiColor3D& color)
    {
        const int size = 64;
        // Small repeatable hash noise (same texture every run)
        auto hash = [](int x, int y) {
            unsigned int h = static_cast<unsigned int>(x) * 374761393u + static_cast<unsigned int>(y) * 668265263u;
            h = (h ^ (h >> 13)) * 1274126177u;
            return static_cast<float>((h ^ (h >> 16)) & 0xFFFF) / 65535.0f;
        };
        std::vector<unsigned char> pixels(static_cast<size_t>(size * size * 4));
        for (int y = 0; y < size; ++y) {
            for (int x = 0; x < size; ++x) {
                // Hena bn3mel "blotches" kbar (8x8 grid, smooth) + grain so3'ayar
                const float gx = x / 8.0f, gy = y / 8.0f;
                const int ix = static_cast<int>(gx), iy = static_cast<int>(gy);
                const float fx = gx - ix, fy = gy - iy;
                const float sx = fx * fx * (3 - 2 * fx), sy = fy * fy * (3 - 2 * fy);
                const float top = hash(ix % 8, iy % 8) + (hash((ix + 1) % 8, iy % 8) - hash(ix % 8, iy % 8)) * sx;
                const float bottom = hash(ix % 8, (iy + 1) % 8) + (hash((ix + 1) % 8, (iy + 1) % 8) - hash(ix % 8, (iy + 1) % 8)) * sx;
                const float blotch = top + (bottom - top) * sy;
                const float shade = 0.88f + 0.16f * blotch + 0.06f * (hash(x + 100, y + 100) - 0.5f);
                const float rgb[3] = { color.r, color.g, color.b };
                unsigned char* p = &pixels[static_cast<size_t>((y * size + x) * 4)];
                for (int c = 0; c < 3; ++c)
                    p[c] = static_cast<unsigned char>(std::clamp(rgb[c] * shade, 0.0f, 1.0f) * 255.0f + 0.5f);
                p[3] = 255;
            }
        }

        unsigned int textureID = 0;
        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, size, size, 0, GL_RGBA,
                     GL_UNSIGNED_BYTE, pixels.data());
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glBindTexture(GL_TEXTURE_2D, 0);
        return textureID;
    }

    // Meshes without texture coordinates get UVs from their position (box projection:
    // use the two axes the face is spread across), so the generated texture is visible.
    static void generateBoxUVs(std::vector<Vertex>& vertices)
    {
        glm::vec2 uvMin(1e9f), uvMax(-1e9f);
        for (const Vertex& v : vertices) {
            uvMin = glm::min(uvMin, v.TexCoords);
            uvMax = glm::max(uvMax, v.TexCoords);
        }
        if (glm::length(uvMax - uvMin) > 1e-4f)
            return; // the mesh already has real UVs
        for (Vertex& v : vertices) {
            const glm::vec3 n = glm::abs(v.Normal);
            glm::vec2 uv;
            if (n.y >= n.x && n.y >= n.z)
                uv = glm::vec2(v.Position.x, v.Position.z);   // floor / top
            else if (n.x >= n.z)
                uv = glm::vec2(v.Position.z, v.Position.y);   // faces looking along X
            else
                uv = glm::vec2(v.Position.x, v.Position.y);   // faces looking along Z
            v.TexCoords = uv * 8.0f;
        }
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
            meshes.push_back(processMesh(mesh, scene, aiMatrix4x4()));
        }
        for (unsigned int i = 0; i < node->mNumChildren; i++)
            processNode(node->mChildren[i], scene);
    }

    // Converts one aiMesh (Assimp's format) into our own Vertex/index/Texture
    // vectors, which is what our Mesh class (and our VAO layout) expects.
    Mesh processMesh(aiMesh* mesh, const aiScene* scene,
                     const aiMatrix4x4& transform)
    {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;
        std::vector<Texture> textures;
        aiMatrix3x3 normalTransform(transform);
        normalTransform.Inverse().Transpose();

        for (unsigned int i = 0; i < mesh->mNumVertices; i++)
        {
            Vertex vertex;
            const aiVector3D position = transform * mesh->mVertices[i];
            vertex.Position = glm::vec3(position.x, position.y, position.z);

            if (mesh->HasNormals())
            {
                const aiVector3D normal = normalTransform * mesh->mNormals[i];
                vertex.Normal = glm::normalize(glm::vec3(normal.x, normal.y, normal.z));
            }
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
            auto diffuseMaps = loadMaterialTextures(material, aiTextureType_DIFFUSE,
                                                   "texture_diffuse", scene);
            if (diffuseMaps.empty())
                diffuseMaps = loadMaterialTextures(material, aiTextureType_BASE_COLOR,
                                                   "texture_diffuse", scene);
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
                    "<generated-material-texture>"
                });
                generateBoxUVs(vertices);
            } else {
                textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());
            }
            auto specularMaps = loadMaterialTextures(material, aiTextureType_SPECULAR,
                                                    "texture_specular", scene);
            textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());
        }

        return Mesh(vertices, indices, textures);
    }

    std::vector<Texture> loadMaterialTextures(aiMaterial* mat, aiTextureType type,
                                               const std::string& typeName,
                                               const aiScene* scene)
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
                const aiTexture* embedded = scene->GetEmbeddedTexture(str.C_Str());
                texture.id = embedded
                    ? textureFromEmbedded(embedded)
                    : TextureFromFile(str.C_Str(), directory, typeName);
                if (texture.id == 0)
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
    if (!data) {
        const std::string texturePath(path);
        const std::size_t separator = texturePath.find_last_of("/\\");
        if (separator != std::string::npos) {
            const std::string fallbackFilename =
                directory + '/' + texturePath.substr(separator + 1);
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
