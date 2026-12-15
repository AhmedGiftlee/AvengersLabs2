#include "InteractiveProps.h"
#include "UI.h"

#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cstring>
#include <cmath>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <tuple>
#include <utility>
#include <vector>

namespace InteractiveProps {

// [PROPS] Object ids used by Scene1.cpp / Scene2.cpp (Dr Room node numbers follow the .glb file order).
const char* const FAN_PART_ID = "fan_cylinder_008";
const char* const MONITOR_ID = "computer_monitor";
const char* const PHONE_BASE_ID = "reception_phone_cube_020";
const char* const PHONE_HANDSET_ID = "reception_phone_handset";
const char* const DOOR_ID = "door_cube_013";
// Scene 2 (Dr Room node ids from Scene2.cpp; numbers follow the GLB node order)
const char* const PHONE2_BASE_ID = "dr_room_node_17";
const char* const PHONE2_HANDSET_ID = "scene2_phone_handset";
const char* const CART_ID = "dr_room_node_14";
const char* const PAPER_ID = "cart_top_paper";
const char* const DESK_ID = "dr_room_node_19";
const char* const DRAWER_ID = "desk_top_drawer";
const char* const CHAIR_ID = "dr_room_node_36";

namespace {
    // [FAN] spin speed + how fast it speeds up / slows down
    const float FAN_MAX_SPEED_DEG = 300.0f; // degrees per second at full speed
    const float FAN_ACCEL_DEG = 150.0f;     // ~2 seconds to spin up / slow down
    float s_fanSpeedDeg = 0.0f;

    // The four fans sit left/right/front/back of the part center.
    // Hena bn3raf el triangle tab3 anhy fan 7asab el direction el akbar (X aw Z).
    int fanGroupFor(const glm::vec3& localPoint)
    {
        if (std::fabs(localPoint.x) > std::fabs(localPoint.z))
            return localPoint.x < 0.0f ? 0 : 1;
        return localPoint.z < 0.0f ? 2 : 3;
    }

    // [PROPS] Helpers to cut triangles out of a model into their own object (so they can move alone).
    // Triangles copied from one source mesh (keeps that mesh's textures).
    struct MeshPiece {
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;
        std::vector<Texture> textures;
    };

    glm::vec3 triangleCentroid(const Mesh& mesh, size_t triangle)
    {
        return (mesh.vertices[mesh.indices[triangle * 3]].Position
              + mesh.vertices[mesh.indices[triangle * 3 + 1]].Position
              + mesh.vertices[mesh.indices[triangle * 3 + 2]].Position) / 3.0f;
    }

    // keep(meshIndex, triangleIndex) chooses the triangles. One piece per source mesh.
    std::vector<MeshPiece> collectTriangles(const Model& source,
                                            const std::function<bool(size_t, size_t)>& keep)
    {
        std::vector<MeshPiece> pieces;
        for (size_t meshIndex = 0; meshIndex < source.meshes.size(); ++meshIndex) {
            const Mesh& mesh = source.meshes[meshIndex];
            MeshPiece piece;
            piece.textures = mesh.textures;
            std::vector<int> newIndex(mesh.vertices.size(), -1);
            for (size_t triangle = 0; triangle * 3 + 2 < mesh.indices.size(); ++triangle) {
                if (!keep(meshIndex, triangle))
                    continue;
                // Nensa5 el triangle w ne3mel remap lel indices
                for (int corner = 0; corner < 3; ++corner) {
                    const unsigned int oldIndex = mesh.indices[triangle * 3 + corner];
                    if (newIndex[oldIndex] < 0) {
                        newIndex[oldIndex] = static_cast<int>(piece.vertices.size());
                        piece.vertices.push_back(mesh.vertices[oldIndex]);
                    }
                    piece.indices.push_back(static_cast<unsigned int>(newIndex[oldIndex]));
                }
            }
            if (!piece.indices.empty())
                pieces.push_back(std::move(piece));
        }
        return pieces;
    }

    // Moves the geometry so `center` becomes the new local origin (the piece turns around it).
    void recenterPieces(std::vector<MeshPiece>& pieces, const glm::vec3& center)
    {
        for (MeshPiece& piece : pieces)
            for (Vertex& vertex : piece.vertices)
                vertex.Position -= center;
    }

    // Copy of the loaded model (keeps directory/texture cache) holding only the pieces.
    std::unique_ptr<Model> modelFromPieces(const Model& source, const std::vector<MeshPiece>& pieces)
    {
        auto model = std::make_unique<Model>(source);
        model->meshes.clear();
        for (const MeshPiece& piece : pieces)
            model->meshes.push_back(Mesh(piece.vertices, piece.indices, piece.textures));
        return model;
    }

    // Connected group id for every triangle of a mesh. Vertices at the same position count
    // as joined, because Assimp duplicates vertices along UV/normal seams.
    std::vector<int> connectedGroups(const Mesh& mesh)
    {
        std::vector<int> parent(mesh.vertices.size());
        for (size_t i = 0; i < parent.size(); ++i)
            parent[i] = static_cast<int>(i);
        auto find = [&](int vertexA) {
            while (parent[vertexA] != vertexA) {
                parent[vertexA] = parent[parent[vertexA]];
                vertexA = parent[vertexA];
            }
            return vertexA;
        };
        auto join = [&](int vertexA, int vertexB) {
            vertexA = find(vertexA);
            vertexB = find(vertexB);
            if (vertexA != vertexB)
                parent[vertexB] = vertexA;
        };

        std::map<std::tuple<long, long, long>, int> firstAtPosition;
        for (size_t i = 0; i < mesh.vertices.size(); ++i) {
            const glm::vec3 scaledPosition = mesh.vertices[i].Position * 10000.0f;
            const auto key = std::make_tuple(std::lround(scaledPosition.x), std::lround(scaledPosition.y), std::lround(scaledPosition.z));
            auto found = firstAtPosition.find(key);
            if (found != firstAtPosition.end())
                join(found->second, static_cast<int>(i));
            else
                firstAtPosition[key] = static_cast<int>(i);
        }
        for (size_t triangle = 0; triangle * 3 + 2 < mesh.indices.size(); ++triangle) {
            join(mesh.indices[triangle * 3], mesh.indices[triangle * 3 + 1]);
            join(mesh.indices[triangle * 3], mesh.indices[triangle * 3 + 2]);
        }

        std::vector<int> groups(mesh.indices.size() / 3);
        for (size_t triangle = 0; triangle < groups.size(); ++triangle)
            groups[triangle] = find(mesh.indices[triangle * 3]);
        return groups;
    }

    int findObject(const SceneInfo& scene, const std::string& id)
    {
        for (int i = 0; i < static_cast<int>(scene.objects.size()); ++i)
            if (scene.objects[i].id == id)
                return i;
        return -1;
    }

    // [COMPUTER] [911] Screen images drawn in code: boot logo, Windows desktop, "YOU SHOULDN'T HAVE DONE THAT".
    // Screen glass rectangle in the computer-monitor.obj local space (measured from the OBJ).
    const float SCREEN_LEFT = -0.262f;
    const float SCREEN_RIGHT = 0.262f;
    const float SCREEN_BOTTOM = 0.140f;
    const float SCREEN_TOP = 0.434f;
    const float SCREEN_Z = 0.0385f; // just in front of the glass so it does not z-fight

    const int SCREEN_W = 640;
    const int SCREEN_H = 360;

    std::unique_ptr<Mesh> s_screenMesh;
    unsigned int s_blackTexture = 0;
    unsigned int s_bootTexture = 0;
    unsigned int s_desktopTexture = 0;
    unsigned int s_scareTexture[2] = { 0, 0 }; // 911 scare message (normal + glitched)

    // Simple RGB image where row 0 is the BOTTOM (same as OpenGL texture rows).
    struct Image {
        int width;
        int height;
        std::vector<unsigned char> pixels;
        Image(int imageWidth = SCREEN_W, int imageHeight = SCREEN_H)
            : width(imageWidth), height(imageHeight),
              pixels(static_cast<size_t>(imageWidth * imageHeight * 3), 0) {}

        void put(int x, int y, int r, int g, int b)
        {
            if (x < 0 || y < 0 || x >= width || y >= height)
                return;
            const size_t i = static_cast<size_t>((y * width + x) * 3);
            pixels[i] = static_cast<unsigned char>(r);
            pixels[i + 1] = static_cast<unsigned char>(g);
            pixels[i + 2] = static_cast<unsigned char>(b);
        }

        void fillRect(int x0, int y0, int x1, int y1, int r, int g, int b)
        {
            for (int y = y0; y < y1; ++y)
                for (int x = x0; x < x1; ++x)
                    put(x, y, r, g, b);
        }
    };

    // Four-pane window logo centered at (cx, cy).
    void drawWindowsLogo(Image& image, int centerX, int centerY, int pane, int gap, int r, int g, int b)
    {
        image.fillRect(centerX - gap / 2 - pane, centerY + gap / 2, centerX - gap / 2, centerY + gap / 2 + pane, r, g, b);
        image.fillRect(centerX + gap / 2, centerY + gap / 2, centerX + gap / 2 + pane, centerY + gap / 2 + pane, r, g, b);
        image.fillRect(centerX - gap / 2 - pane, centerY - gap / 2 - pane, centerX - gap / 2, centerY - gap / 2, r, g, b);
        image.fillRect(centerX + gap / 2, centerY - gap / 2 - pane, centerX + gap / 2 + pane, centerY - gap / 2, r, g, b);
    }

    Image makeBootImage()
    {
        // Black screen, blue logo, and a ring of loading dots under it.
        Image image;
        drawWindowsLogo(image, SCREEN_W / 2, 210, 34, 6, 0, 120, 215);
        for (int i = 0; i < 6; ++i) {
            const float angle = 6.2831853f * static_cast<float>(i) / 6.0f;
            const int dx = static_cast<int>(std::cos(angle) * 18.0f);
            const int dy = static_cast<int>(std::sin(angle) * 18.0f);
            image.fillRect(SCREEN_W / 2 + dx - 3, 110 + dy - 3, SCREEN_W / 2 + dx + 3, 110 + dy + 3,
                           230, 230, 230);
        }
        return image;
    }

    // Writes text with the UI pixel font. (x, top) = top-left corner, scale = image pixels per font pixel.
    void drawText(Image& image, const char* text, int x, int top, int scale, int r, int g, int b)
    {
        for (const char* letter = text; *letter; ++letter, x += 6 * scale) {
            unsigned char rows[7];
            UI::glyphRows(*letter, rows);
            for (int glyphRow = 0; glyphRow < 7; ++glyphRow)
                for (int glyphColumn = 0; glyphColumn < 5; ++glyphColumn)
                    if (rows[glyphRow] & (1 << (4 - glyphColumn)))
                        image.fillRect(x + glyphColumn * scale, top - (glyphRow + 1) * scale,
                                       x + (glyphColumn + 1) * scale, top - glyphRow * scale, r, g, b);
        }
    }

    int textWidthPixels(const char* text, int scale)
    {
        return static_cast<int>(std::strlen(text)) * 6 * scale - scale;
    }

    // 911 scare: red noise + scanlines and "YOU SHOULDN'T HAVE DONE THAT".
    // glitch = 1 shifts the text and adds broken bars; the screen flips between both.
    Image makeScareImage(int glitch)
    {
        Image image;
        unsigned int seed = 1234u + static_cast<unsigned int>(glitch) * 77u;
        for (int y = 0; y < SCREEN_H; ++y) {
            for (int x = 0; x < SCREEN_W; ++x) {
                seed = seed * 1664525u + 1013904223u;
                const int noise = static_cast<int>((seed >> 24) & 0xFF);
                const int scanline = (y % 4 == 0) ? 0 : 1; // dark line every 4 rows
                image.put(x, y, (15 + noise / 5) * scanline, 0, 0);
            }
        }

        const char* line1 = "YOU SHOULDN'T";
        const char* line2 = "HAVE DONE THAT";
        const int scale = 6;
        const int shift = glitch ? 7 : 0;
        const int x1 = (SCREEN_W - textWidthPixels(line1, scale)) / 2 + shift;
        const int x2 = (SCREEN_W - textWidthPixels(line2, scale)) / 2 - shift;
        // Dark red "shadow" copy offset a bit, then the bright red text on top
        drawText(image, line1, x1 + 5, 248, scale, 90, 0, 0);
        drawText(image, line2, x2 + 5, 158, scale, 90, 0, 0);
        drawText(image, line1, x1, 252, scale, 255, 25, 25);
        drawText(image, line2, x2, 162, scale, 255, 25, 25);

        if (glitch) {
            // Kam 5at mekasar 3ashan el screen yeban "glitched"
            image.fillRect(0, 200, SCREEN_W, 204, 200, 20, 20);
            image.fillRect(60, 110, SCREEN_W - 120, 113, 160, 0, 0);
            image.fillRect(0, 290, SCREEN_W / 2, 292, 230, 40, 40);
        }
        return image;
    }

    Image makeDesktopImage()
    {
        Image image;

        // Wallpaper: dark blue at the bottom -> lighter blue at the top, with a soft glow.
        for (int y = 0; y < SCREEN_H; ++y) {
            for (int x = 0; x < SCREEN_W; ++x) {
                const float heightFraction = static_cast<float>(y) / SCREEN_H;
                const float dx = (x - SCREEN_W * 0.5f) / SCREEN_W;
                const float dy = (y - SCREEN_H * 0.55f) / SCREEN_H;
                const float glow = std::fmax(0.0f, 1.0f - std::sqrt(dx * dx + dy * dy) * 2.2f);
                image.put(x, y,
                          static_cast<int>(10 + 60 * glow),
                          static_cast<int>(40 + 70 * heightFraction + 90 * glow),
                          static_cast<int>(110 + 90 * heightFraction + 60 * glow));
            }
        }
        drawWindowsLogo(image, SCREEN_W / 2, 200, 44, 8, 150, 215, 255);

        // Desktop icons (Recycle Bin, folder, This PC) with white name bars.
        const int iconColors[3][3] = { {205, 205, 215}, {250, 200, 70}, {90, 175, 250} };
        for (int i = 0; i < 3; ++i) {
            const int top = SCREEN_H - 14 - i * 58;
            image.fillRect(16, top - 30, 46, top, iconColors[i][0], iconColors[i][1], iconColors[i][2]);
            image.fillRect(12, top - 40, 50, top - 35, 240, 240, 240);
        }

        // Taskbar with start button, pinned apps and the clock.
        image.fillRect(0, 0, SCREEN_W, 28, 22, 24, 34);
        drawWindowsLogo(image, 22, 14, 7, 2, 0, 150, 255);
        const int appColors[3][3] = { {250, 200, 70}, {40, 140, 230}, {230, 90, 60} };
        for (int i = 0; i < 3; ++i)
            image.fillRect(48 + i * 30, 5, 66 + i * 30, 23, appColors[i][0], appColors[i][1], appColors[i][2]);
        image.fillRect(SCREEN_W - 58, 16, SCREEN_W - 14, 20, 235, 235, 235);
        image.fillRect(SCREEN_W - 62, 7, SCREEN_W - 10, 11, 200, 200, 200);
        return image;
    }

    unsigned int uploadTexture(const unsigned char* pixels, int width, int height)
    {
        unsigned int texture = 0;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        GLint unpackAlignWas = 4;
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &unpackAlignWas);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
        glPixelStorei(GL_UNPACK_ALIGNMENT, unpackAlignWas);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D, 0);
        return texture;
    }

    // Same transform order as SceneSystem::drawObject (translate, Y, X, Z, scale).
    glm::mat4 objectMatrix(const SceneObject& object)
    {
        const glm::vec3 pos = object.basePosition + object.animPositionOffset;
        const glm::vec3 rot = object.baseRotationDeg + object.animRotationOffsetDeg;
        const glm::vec3 scl = object.baseScale + object.animScaleOffset;
        glm::mat4 matrix(1.0f);
        matrix = glm::translate(matrix, pos);
        matrix = glm::rotate(matrix, glm::radians(rot.y), glm::vec3(0.0f, 1.0f, 0.0f));
        matrix = glm::rotate(matrix, glm::radians(rot.x), glm::vec3(1.0f, 0.0f, 0.0f));
        matrix = glm::rotate(matrix, glm::radians(rot.z), glm::vec3(0.0f, 0.0f, 1.0f));
        return glm::scale(matrix, scl);
    }
}

namespace {
    glm::vec3 modelMin(const Model& model)
    {
        glm::vec3 minP(1e9f);
        for (const Mesh& mesh : model.meshes)
            for (const Vertex& vertex : mesh.vertices)
                minP = glm::min(minP, vertex.Position);
        return minP;
    }

    // Moves the chosen triangles of an object into a NEW object, centered on them.
    // The source object keeps the rest. Returns the new object index (-1 if nothing chosen).
    int splitOff(LoadedScene& scene, int sourceIndex, const std::string& newId,
                 const std::function<bool(size_t, size_t)>& isPart, glm::vec3* localCenterOut)
    {
        const SceneObject source = scene.info.objects[sourceIndex];
        const Model& sourceModel = *scene.models[source.modelIndex];

        std::vector<MeshPiece> partPieces = collectTriangles(sourceModel, isPart);
        if (partPieces.empty())
            return -1;
        std::vector<MeshPiece> restPieces = collectTriangles(sourceModel, [&](size_t meshIndex, size_t triangle) {
            return !isPart(meshIndex, triangle);
        });

        // El part el gdeed yelef / yet7arak 7awalen el center beta3o
        glm::vec3 minP(1e9f), maxP(-1e9f);
        for (const MeshPiece& piece : partPieces) {
            for (const Vertex& vertex : piece.vertices) {
                minP = glm::min(minP, vertex.Position);
                maxP = glm::max(maxP, vertex.Position);
            }
        }
        const glm::vec3 center = (minP + maxP) * 0.5f;
        recenterPieces(partPieces, center);
        if (localCenterOut)
            *localCenterOut = center;

        SceneObject part = source;
        part.id = newId;
        part.modelIndex = static_cast<int>(scene.models.size());
        part.basePosition = source.basePosition + center;
        scene.models.push_back(modelFromPieces(sourceModel, partPieces));

        scene.info.objects[sourceIndex].modelIndex = static_cast<int>(scene.models.size());
        scene.models.push_back(modelFromPieces(sourceModel, restPieces));

        scene.info.objects.push_back(part);
        return static_cast<int>(scene.info.objects.size()) - 1;
    }

    // Splits off every connected piece whose bounding box passes the test. The test gets
    // the box measured from the source model's minimum corner (same numbers as the GLB file).
    int splitByBounds(LoadedScene& scene, const std::string& sourceId, const std::string& newId,
                      const std::function<bool(const glm::vec3&, const glm::vec3&)>& test,
                      glm::vec3* localCenterOut)
    {
        const int sourceIndex = findObject(scene.info, sourceId);
        if (sourceIndex < 0)
            return -1;
        const Model& sourceModel = *scene.models[scene.info.objects[sourceIndex].modelIndex];
        const glm::vec3 origin = modelMin(sourceModel);

        std::vector<std::vector<int>> groups;
        std::map<std::pair<size_t, int>, std::pair<glm::vec3, glm::vec3>> groupBox;
        for (size_t meshIndex = 0; meshIndex < sourceModel.meshes.size(); ++meshIndex) {
            const Mesh& mesh = sourceModel.meshes[meshIndex];
            groups.push_back(connectedGroups(mesh));
            for (size_t triangle = 0; triangle < groups.back().size(); ++triangle) {
                auto key = std::make_pair(meshIndex, groups.back()[triangle]);
                auto found = groupBox.find(key);
                if (found == groupBox.end())
                    found = groupBox.emplace(key, std::make_pair(glm::vec3(1e9f), glm::vec3(-1e9f))).first;
                for (int corner = 0; corner < 3; ++corner) {
                    const glm::vec3 point = mesh.vertices[mesh.indices[triangle * 3 + corner]].Position - origin;
                    found->second.first = glm::min(found->second.first, point);
                    found->second.second = glm::max(found->second.second, point);
                }
            }
        }
        return splitOff(scene, sourceIndex, newId, [&](size_t meshIndex, size_t triangle) {
            const auto& box = groupBox[std::make_pair(meshIndex, groups[meshIndex][triangle])];
            return test(box.first, box.second);
        }, localCenterOut);
    }

    // Quad corner1-corner2-corner3-corner4 (counter-clockwise seen from the normal side), UV 0..1.
    void addQuad(MeshPiece& piece, const glm::vec3& corner1, const glm::vec3& corner2,
                 const glm::vec3& corner3, const glm::vec3& corner4, const glm::vec3& normal)
    {
        const unsigned int start = static_cast<unsigned int>(piece.vertices.size());
        piece.vertices.push_back({ corner1, normal, glm::vec2(0.0f, 0.0f) });
        piece.vertices.push_back({ corner2, normal, glm::vec2(1.0f, 0.0f) });
        piece.vertices.push_back({ corner3, normal, glm::vec2(1.0f, 1.0f) });
        piece.vertices.push_back({ corner4, normal, glm::vec2(0.0f, 1.0f) });
        const unsigned int quad[6] = { 0, 1, 2, 0, 2, 3 };
        for (unsigned int i : quad)
            piece.indices.push_back(start + i);
    }

    // [DRAWER] [PAPER] Blood stains painted onto textures (tools, cloth, paper).
    // Small repeatable random numbers (same stains every run).
    struct Random {
        unsigned int state;
        float next()
        {
            state = state * 1664525u + 1013904223u;
            return static_cast<float>((state >> 8) & 0xFFFF) / 65535.0f;
        }
    };

    // Paints dark red blood stains (with a few drips) onto an RGBA image.
    void paintBlood(std::vector<unsigned char>& rgba, int width, int height,
                    unsigned int seed, int stainCount)
    {
        Random random{ seed };
        const float size = static_cast<float>(std::min(width, height));
        for (int stain = 0; stain < stainCount; ++stain) {
            const float centerX = random.next() * width;
            const float centerY = random.next() * height;
            const float radius = size * (0.03f + 0.09f * random.next());
            const float strength = 0.65f + 0.3f * random.next();
            const bool drip = (stain % 3) == 0;
            const float red = 95.0f + 45.0f * random.next();
            const float wobble = random.next() * 6.0f;

            const int x0 = static_cast<int>(centerX - radius * 1.3f), x1 = static_cast<int>(centerX + radius * 1.3f);
            const int y0 = static_cast<int>(centerY - radius * 1.3f);
            const int y1 = static_cast<int>(centerY + radius * (drip ? 3.5f : 1.3f));
            for (int y = std::max(0, y0); y < std::min(height, y1); ++y) {
                for (int x = std::max(0, x0); x < std::min(width, x1); ++x) {
                    const float dx = (x - centerX) / radius;
                    const float dy = (y - centerY) / radius;
                    // Hena el 7arf beta3 el bo2a mesh dayra kamla (sin) 3ashan tebaan zay dam
                    const float edge = 1.0f + 0.25f * std::sin(std::atan2(dy, dx) * 5.0f + wobble);
                    float alpha = 0.0f;
                    const float distance = std::sqrt(dx * dx + dy * dy);
                    if (distance < edge)
                        alpha = strength * std::fmin(1.0f, (edge - distance) * 3.0f);
                    // Drip: narrow streak running down from the stain
                    if (drip && dy > 0.0f && dy < 3.5f && std::fabs(dx) < 0.15f)
                        alpha = std::fmax(alpha, strength * (1.0f - dy / 3.5f));
                    if (alpha <= 0.0f)
                        continue;
                    unsigned char* pixel = &rgba[static_cast<size_t>((y * width + x) * 4)];
                    pixel[0] = static_cast<unsigned char>(pixel[0] * (1.0f - alpha) + red * alpha);
                    pixel[1] = static_cast<unsigned char>(pixel[1] * (1.0f - alpha) + 4.0f * alpha);
                    pixel[2] = static_cast<unsigned char>(pixel[2] * (1.0f - alpha) + 4.0f * alpha);
                }
            }
        }
    }

    unsigned int uploadRgbaTexture(const std::vector<unsigned char>& rgba, int width, int height)
    {
        unsigned int texture = 0;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glBindTexture(GL_TEXTURE_2D, 0);
        return texture;
    }

    // Loads an image file and returns a copy with blood stains painted on (0 if it fails).
    unsigned int makeBloodyTexture(const std::string& file, unsigned int seed)
    {
        int width = 0, height = 0, channels = 0;
        unsigned char* data = stbi_load(file.c_str(), &width, &height, &channels, 4);
        if (!data)
            return 0;
        std::vector<unsigned char> rgba(data, data + static_cast<size_t>(width) * height * 4);
        stbi_image_free(data);
        paintBlood(rgba, width, height, seed, 22);
        return uploadRgbaTexture(rgba, width, height);
    }

    // Stained cloth for the drawer floor.
    unsigned int makeBloodyClothTexture()
    {
        const int size = 128;
        std::vector<unsigned char> rgba(static_cast<size_t>(size * size * 4));
        Random random{ 77u };
        for (int i = 0; i < size * size; ++i) {
            const float noise = 0.85f + 0.15f * random.next();
            rgba[i * 4] = static_cast<unsigned char>(205 * noise);
            rgba[i * 4 + 1] = static_cast<unsigned char>(195 * noise);
            rgba[i * 4 + 2] = static_cast<unsigned char>(175 * noise);
            rgba[i * 4 + 3] = 255;
        }
        paintBlood(rgba, size, size, 4242u, 9);
        return uploadRgbaTexture(rgba, size, size);
    }

    unsigned int makeColorTexture(unsigned char r, unsigned char g, unsigned char b)
    {
        std::vector<unsigned char> rgba = { r, g, b, 255 };
        return uploadRgbaTexture(rgba, 1, 1);
    }

    // One round blood stain (wobbly edge, optional drip) blended onto an RGBA image.
    void paintStain(std::vector<unsigned char>& rgba, int width, int height, float centerX, float centerY,
                    float radius, float strength, bool drip, float wobble, float red, float aspect = 1.0f)
    {
        // aspect > 1 stretches the stain sideways (a smear across the text line)
        const float radiusX = radius * aspect;
        const int x0 = static_cast<int>(centerX - radiusX * 1.3f), x1 = static_cast<int>(centerX + radiusX * 1.3f) + 1;
        const int y0 = static_cast<int>(centerY - radius * (drip ? 3.5f : 1.3f));
        const int y1 = static_cast<int>(centerY + radius * 1.3f) + 1;
        for (int y = std::max(0, y0); y < std::min(height, y1); ++y) {
            for (int x = std::max(0, x0); x < std::min(width, x1); ++x) {
                const float dx = (x - centerX) / radiusX;
                const float dy = (y - centerY) / radius;
                // Two mixed waves on the edge = irregular blob (not a neat star shape)
                const float angle = std::atan2(dy, dx);
                const float edge = 1.0f + 0.16f * std::sin(angle * 3.0f + wobble)
                                        + 0.09f * std::sin(angle * 7.0f + wobble * 2.3f);
                const float distance = std::sqrt(dx * dx + dy * dy);
                float alpha = (distance < edge) ? strength * std::fmin(1.0f, (edge - distance) * 3.0f) : 0.0f;
                // Drip runs DOWN the paper (image row 0 = bottom, so toward smaller y)
                if (drip && dy < 0.0f && dy > -3.5f && std::fabs(dx) < 0.15f)
                    alpha = std::fmax(alpha, strength * (1.0f + dy / 3.5f));
                if (alpha <= 0.0f)
                    continue;
                unsigned char* pixel = &rgba[static_cast<size_t>((y * width + x) * 4)];
                pixel[0] = static_cast<unsigned char>(pixel[0] * (1.0f - alpha) + red * alpha);
                pixel[1] = static_cast<unsigned char>(pixel[1] * (1.0f - alpha) + 6.0f * alpha);
                pixel[2] = static_cast<unsigned char>(pixel[2] * (1.0f - alpha) + 6.0f * alpha);
            }
        }
    }

    // The doctor's notes written on lined paper, with blood scattered over the whole sheet
    // and a few bigger stains over the text. coveredOut = share of the ink hidden by blood.
    // [PAPER] Paper texture: lined paper + doctor notes (doctorNoteLines) + blood (about 20% of the text hidden).
    unsigned int makeBloodyNotesTexture(float* coveredOut)
    {
        const int width = 768, height = 960; // same 4:5 shape as the paper sheet
        const int scale = 3;                 // one font pixel = 3x3 image pixels
        const int lineHeight = 7 * scale + 9;
        const int margin = 48;
        const int inkR = 30, inkG = 28, inkB = 70; // dark blue-black pen

        Image page(width, height);
        Random random{ 31u };
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                const float grain = 0.9f + 0.1f * random.next(); // paper grain
                page.put(x, y, static_cast<int>(232 * grain), static_cast<int>(224 * grain), static_cast<int>(200 * grain));
            }
        }

        // Ruled lines under every line, then the text (top line at the top of the page)
        const std::vector<std::string>& lines = doctorNoteLines();
        const int top = height - margin;
        for (size_t i = 0; i < lines.size(); ++i) {
            const int lineTop = top - static_cast<int>(i) * lineHeight;
            page.fillRect(margin - 12, lineTop - 7 * scale - 4, width - margin + 12, lineTop - 7 * scale - 2,
                          170, 185, 215);
        }
        for (size_t i = 0; i < lines.size(); ++i)
            drawText(page, lines[i].c_str(), margin, top - static_cast<int>(i) * lineHeight,
                     scale, inkR, inkG, inkB);

        // Remember where the ink is, so we can measure how much the blood hides
        std::vector<unsigned char> rgba(static_cast<size_t>(width * height * 4));
        std::vector<char> ink(static_cast<size_t>(width * height), 0);
        for (int i = 0; i < width * height; ++i) {
            const unsigned char* src = &page.pixels[static_cast<size_t>(i * 3)];
            ink[i] = (src[0] == inkR && src[1] == inkG && src[2] == inkB) ? 1 : 0;
            rgba[i * 4] = src[0];
            rgba[i * 4 + 1] = src[1];
            rgba[i * 4 + 2] = src[2];
            rgba[i * 4 + 3] = 255;
        }

        // 1) Tiny droplets all over the sheet
        for (int stain = 0; stain < 70; ++stain)
            paintStain(rgba, width, height, random.next() * width, random.next() * height,
                       2.0f + 5.0f * random.next(), 0.85f, false, random.next() * 6.0f, 110.0f + 40.0f * random.next());
        // 2) Medium splatters, also anywhere (some drip)
        for (int stain = 0; stain < 14; ++stain)
            paintStain(rgba, width, height, random.next() * width, random.next() * height,
                       9.0f + 13.0f * random.next(), 0.8f, stain % 3 == 0, random.next() * 6.0f, 100.0f + 40.0f * random.next());
        // 3) Bigger stains + smears spread over the text: x, y, radius, sideways stretch.
        //    Tuned so roughly 20% of the writing is hidden and 80% stays readable.
        const float big[6][4] = {
            { 560.0f, 840.0f, 70.0f, 1.3f }, { 170.0f, 655.0f, 64.0f, 1.6f }, { 590.0f, 520.0f, 75.0f, 1.2f },
            { 330.0f, 385.0f, 60.0f, 1.8f }, { 150.0f, 275.0f, 56.0f, 1.4f }, { 420.0f, 730.0f, 43.0f, 2.3f } };
        for (int stain = 0; stain < 6; ++stain) {
            paintStain(rgba, width, height, big[stain][0], big[stain][1], big[stain][2], 0.93f, stain % 2 == 0,
                       random.next() * 6.0f, 105.0f + 30.0f * random.next(), big[stain][3]);
            // A few drops flicked around each big stain
            for (int drop = 0; drop < 6; ++drop) {
                const float angle = random.next() * 6.2831853f;
                const float dist = big[stain][2] * big[stain][3] * (1.3f + 1.0f * random.next());
                paintStain(rgba, width, height, big[stain][0] + std::cos(angle) * dist, big[stain][1] + std::sin(angle) * dist,
                           2.0f + 4.0f * random.next(), 0.9f, false, random.next() * 6.0f, 120.0f);
            }
        }

        // How much ink is now under blood (red clearly above the ink and paper colors)
        int inkPixels = 0, coveredPixels = 0;
        for (int i = 0; i < width * height; ++i) {
            if (!ink[i])
                continue;
            ++inkPixels;
            if (rgba[i * 4] > 75 && rgba[i * 4 + 1] < 45)
                ++coveredPixels;
        }
        if (coveredOut)
            *coveredOut = inkPixels > 0 ? static_cast<float>(coveredPixels) / inkPixels : 0.0f;
        return uploadRgbaTexture(rgba, width, height);
    }

    // Puts the notes texture on the split paper quad. UVs are rebuilt from the sheet's
    // corners: text top = far edge (+z, toward the wall), text left = +x (the camera looks +z).
    void applyNotesToPaper(LoadedScene& scene, int paperIndex)
    {
        Model& paper = *scene.models[scene.info.objects[paperIndex].modelIndex];
        glm::vec3 minP(1e9f), maxP(-1e9f);
        for (const Mesh& mesh : paper.meshes)
            for (const Vertex& vertex : mesh.vertices) {
                minP = glm::min(minP, vertex.Position);
                maxP = glm::max(maxP, vertex.Position);
            }
        const float sizeX = std::fmax(maxP.x - minP.x, 0.0001f);
        const float sizeZ = std::fmax(maxP.z - minP.z, 0.0001f);

        float covered = 0.0f;
        const unsigned int notes = makeBloodyNotesTexture(&covered);
        for (Mesh& mesh : paper.meshes) {
            for (Vertex& vertex : mesh.vertices)
                vertex.TexCoords = glm::vec2((maxP.x - vertex.Position.x) / sizeX, (vertex.Position.z - minP.z) / sizeZ);
            mesh.updateVertexData();
            mesh.textures = { Texture{ notes, "texture_diffuse", "<doctor-notes>" } };
        }
        std::cout << "Scene2: doctor's notes on the cart paper, blood covers "
                  << static_cast<int>(covered * 100.0f + 0.5f) << "% of the text\n";
    }
}

// [FAN] The waiting room OBJ has 4 fans in one part; split them so each spins around its own hub.
void splitCeilingFans(LoadedScene& scene)
{
    const int fanObjectIndex = findObject(scene.info, FAN_PART_ID);
    if (fanObjectIndex < 0) {
        std::cerr << "InteractiveProps: ceiling fan part not found; fans will not spin\n";
        return;
    }

    const SceneObject fanPart = scene.info.objects[fanObjectIndex];
    const Model& source = *scene.models[fanPart.modelIndex];

    for (int fan = 0; fan < 4; ++fan) {
        std::vector<MeshPiece> pieces = collectTriangles(source, [&](size_t meshIndex, size_t triangle) {
            return fanGroupFor(triangleCentroid(source.meshes[meshIndex], triangle)) == fan;
        });

        // El hub (el rod elly fo2) howa el vertices elly a3la men el blades.
        // Center el hub = el axis elly el fan btlef 7awaleh.
        glm::vec2 hubMin(1e9f), hubMax(-1e9f);
        for (const MeshPiece& piece : pieces) {
            for (const Vertex& vertex : piece.vertices) {
                if (vertex.Position.y > 0.25f) {
                    hubMin = glm::min(hubMin, glm::vec2(vertex.Position.x, vertex.Position.z));
                    hubMax = glm::max(hubMax, glm::vec2(vertex.Position.x, vertex.Position.z));
                }
            }
        }
        if (hubMin.x > hubMax.x) {
            std::cerr << "InteractiveProps: fan " << fan << " has no hub; fans stay as one part\n";
            return;
        }
        const glm::vec3 hub((hubMin.x + hubMax.x) * 0.5f, 0.0f, (hubMin.y + hubMax.y) * 0.5f);
        recenterPieces(pieces, hub);

        SceneObject fanObject = fanPart;
        fanObject.modelIndex = static_cast<int>(scene.models.size());
        fanObject.basePosition = fanPart.basePosition + hub;
        scene.models.push_back(modelFromPieces(source, pieces));

        // Awel fan ya5od makan el part el adeem, el ba2y yetzawdo fel a5er
        if (fan == 0)
            scene.info.objects[fanObjectIndex] = fanObject;
        else
            scene.info.objects.push_back(fanObject);
    }
}

// [PHONE] [PHONE2] Cut the handset out of a phone model (second biggest piece) so it can be lifted.
bool splitPhoneHandset(LoadedScene& scene, const std::string& baseId, const std::string& handsetId)
{
    const int phoneObjectIndex = findObject(scene.info, baseId);
    if (phoneObjectIndex < 0) {
        std::cerr << "InteractiveProps: phone '" << baseId << "' not found\n";
        return false;
    }
    const Model& source = *scene.models[scene.info.objects[phoneObjectIndex].modelIndex];

    // El phone kolo part wa7ed: el base howa akbar 7etta, w el handset (el sama3a)
    // tany akbar 7etta. El zoraar / el dial as3'ar menhom.
    std::vector<std::vector<int>> groups;
    std::map<std::pair<size_t, int>, int> triangleCount;
    for (size_t meshIndex = 0; meshIndex < source.meshes.size(); ++meshIndex) {
        groups.push_back(connectedGroups(source.meshes[meshIndex]));
        for (int group : groups.back())
            ++triangleCount[std::make_pair(meshIndex, group)];
    }
    std::vector<std::pair<int, std::pair<size_t, int>>> bySize;
    for (const auto& entry : triangleCount)
        bySize.push_back(std::make_pair(entry.second, entry.first));
    std::sort(bySize.begin(), bySize.end(),
              [](const auto& first, const auto& second) { return first.first > second.first; });
    if (bySize.size() < 2) {
        std::cerr << "InteractiveProps: phone handset not found; phone stays one piece\n";
        return false;
    }
    const std::pair<size_t, int> handset = bySize[1].second;
    return splitOff(scene, phoneObjectIndex, handsetId, [&](size_t meshIndex, size_t triangle) {
        return meshIndex == handset.first && groups[meshIndex][triangle] == handset.second;
    }, nullptr) >= 0;
}

// [DOOR] Mirror the door handle to the free edge so the door opens from the handle side.
void moveDoorHandleToFreeEdge(LoadedScene& scene)
{
    const int doorObjectIndex = findObject(scene.info, DOOR_ID);
    if (doorObjectIndex < 0) {
        std::cerr << "InteractiveProps: interactive door not found\n";
        return;
    }
    SceneObject& door = scene.info.objects[doorObjectIndex];
    const Model& source = *scene.models[door.modelIndex];

    // Copy every triangle; the handle is its own mesh (door_handle material).
    std::vector<MeshPiece> pieces = collectTriangles(source, [](size_t, size_t) { return true; });
    bool movedHandle = false;
    for (MeshPiece& piece : pieces) {
        float minY = 1e9f, maxY = -1e9f;
        for (const Vertex& vertex : piece.vertices) {
            minY = std::fmin(minY, vertex.Position.y);
            maxY = std::fmax(maxY, vertex.Position.y);
        }
        // El door body tool-ha 3 units; el handle as3'ar men 0.5 -> da el handle
        if (maxY - minY > 0.5f)
            continue;

        // Mirror z -> -z: el handle yerou7 lel edge el tany (el free edge, mesh el hinge)
        for (Vertex& vertex : piece.vertices) {
            vertex.Position.z = -vertex.Position.z;
            vertex.Normal.z = -vertex.Normal.z;
        }
        // Mirroring flips the triangle winding, so swap two corners to keep faces facing out
        for (size_t i = 0; i + 2 < piece.indices.size(); i += 3)
            std::swap(piece.indices[i + 1], piece.indices[i + 2]);
        movedHandle = true;
    }
    if (!movedHandle) {
        std::cerr << "InteractiveProps: door handle mesh not found; door left unchanged\n";
        return;
    }

    door.modelIndex = static_cast<int>(scene.models.size());
    scene.models.push_back(modelFromPieces(source, pieces));
}

namespace {
    // Top drawer of the desk pedestal: split the front + handle out of the desk, then add
    // a drawer box (hidden inside the desk while closed) with bloody tools inside it.
    // [DRAWER] Drawer front + hidden box + 3 bloody tools (positions in the tools list below).
    bool buildBloodyDrawer(LoadedScene& scene)
    {
        const int deskIndex = findObject(scene.info, DESK_ID);
        if (deskIndex < 0) {
            std::cerr << "InteractiveProps: desk not found; no drawer\n";
            return false;
        }
        const glm::vec3 deskOrigin = modelMin(*scene.models[scene.info.objects[deskIndex].modelIndex]);

        // Measured from the desk's min corner: the top drawer front is 0.72-0.89 high
        // on the front face (z close to 0); the middle/bottom drawers are lower.
        glm::vec3 drawerCenter(0.0f);
        const int drawerIndex = splitByBounds(scene, DESK_ID, DRAWER_ID,
            [](const glm::vec3& minCorner, const glm::vec3& maxCorner) {
                return minCorner.y > 0.715f && maxCorner.y < 0.895f && minCorner.z < 0.05f;
            }, &drawerCenter);
        if (drawerIndex < 0) {
            std::cerr << "InteractiveProps: top drawer front not found\n";
            return false;
        }
        Model& drawer = *scene.models[scene.info.objects[drawerIndex].modelIndex];

        // Desk measurement (from its min corner) -> drawer local space
        auto toLocal = [&](float x, float y, float z) {
            return glm::vec3(x, y, z) + deskOrigin - drawerCenter;
        };

        // Drawer box: +z goes into the desk. 0.45 deep, so it stays inside when closed.
        const float x0 = 0.07f, x1 = 0.57f, floorY = 0.735f, topY = 0.86f;
        const float zFront = 0.045f, zBack = 0.495f;

        MeshPiece floor;
        floor.textures = { Texture{ makeBloodyClothTexture(), "texture_diffuse", "<drawer-cloth>" } };
        addQuad(floor, toLocal(x0, floorY, zFront), toLocal(x1, floorY, zFront),
                toLocal(x1, floorY, zBack), toLocal(x0, floorY, zBack), glm::vec3(0.0f, 1.0f, 0.0f));

        MeshPiece walls;
        walls.textures = { Texture{ makeColorTexture(58, 38, 26), "texture_diffuse", "<drawer-wood>" } };
        addQuad(walls, toLocal(x0, floorY, zFront), toLocal(x0, floorY, zBack),
                toLocal(x0, topY, zBack), toLocal(x0, topY, zFront), glm::vec3(1.0f, 0.0f, 0.0f));
        addQuad(walls, toLocal(x1, floorY, zBack), toLocal(x1, floorY, zFront),
                toLocal(x1, topY, zFront), toLocal(x1, topY, zBack), glm::vec3(-1.0f, 0.0f, 0.0f));
        addQuad(walls, toLocal(x0, floorY, zBack), toLocal(x1, floorY, zBack),
                toLocal(x1, topY, zBack), toLocal(x0, topY, zBack), glm::vec3(0.0f, 0.0f, -1.0f));

        drawer.meshes.push_back(Mesh(floor.vertices, floor.indices, floor.textures));
        drawer.meshes.push_back(Mesh(walls.vertices, walls.indices, walls.textures));

        // Tools lie flat in the front part of the drawer (the part that slides out).
        struct ToolPlacement {
            const char* path;
            float scale, yawDeg, x, z, lift;
        };
        const ToolPlacement tools[3] = {
            { "assets/models/scene2/drawer_tools/stethoscope/stethoscope.obj", 0.7f, 15.0f, 0.20f, 0.25f, 0.0f },
            { "assets/models/scene2/drawer_tools/syringe/syringe.obj", 0.9f, 90.0f, 0.47f, 0.27f, 0.0f },
            { "assets/models/scene2/drawer_tools/scissors/scissors.obj", 1.0f, -30.0f, 0.30f, 0.11f, 0.02f },
        };
        for (int i = 0; i < 3; ++i) {
            Model tool(tools[i].path);
            if (tool.meshes.empty()) {
                std::cerr << "InteractiveProps: drawer tool missing at " << tools[i].path << '\n';
                continue;
            }

            // Kol texture lel tool bntla3 nos5a feeha dam (blood stains) w nbadel beeha
            std::map<std::string, unsigned int> bloody;
            for (Mesh& mesh : tool.meshes) {
                for (Texture& texture : mesh.textures) {
                    if (texture.type != "texture_diffuse" || texture.path.empty() || texture.path[0] == '<')
                        continue;
                    if (bloody.find(texture.path) == bloody.end())
                        bloody[texture.path] = makeBloodyTexture(tool.directory + "/" + texture.path,
                                                                 1000u + static_cast<unsigned int>(i) * 97u);
                    if (bloody[texture.path] != 0)
                        texture.id = bloody[texture.path];
                }
            }

            const glm::mat4 turn = glm::rotate(glm::mat4(1.0f), glm::radians(tools[i].yawDeg),
                                               glm::vec3(0.0f, 1.0f, 0.0f));
            const glm::vec3 place = toLocal(tools[i].x, floorY + 0.002f + tools[i].lift, tools[i].z);
            for (Mesh& mesh : tool.meshes) {
                for (Vertex& vertex : mesh.vertices) {
                    vertex.Position = glm::vec3(turn * glm::vec4(vertex.Position * tools[i].scale, 1.0f)) + place;
                    vertex.Normal = glm::vec3(turn * glm::vec4(vertex.Normal, 0.0f));
                }
                mesh.updateVertexData();
                drawer.meshes.push_back(std::move(mesh));
            }
        }
        return true;
    }
}

// [SCENE2] [PROPS] Prepare the 4 Scene 2 interactive pieces (phone handset, paper, drawer, chair).
int prepareScene2Props(LoadedScene& scene)  // Prepare independent action targets before Scene2 matches their IDs.
{
    int ready = 0;  // Count successful preparations separately from configured objects.
    if (splitPhoneHandset(scene, PHONE2_BASE_ID, PHONE2_HANDSET_ID))  // Separate the green handset from its stationary base.
        ++ready;  // Count the phone only if splitting succeeded.

    // The top-shelf paper of the rolling cart: a flat sheet above 0.7 that is smaller than the shelf
    const int paperIndex = splitByBounds(scene, CART_ID, PAPER_ID, [](const glm::vec3& minCorner, const glm::vec3& maxCorner) {  // Search the built-in cart geometry for a loose sheet.
            return maxCorner.y - minCorner.y < 0.01f && minCorner.y > 0.7f && maxCorner.x - minCorner.x < 0.4f && maxCorner.z - minCorner.z < 0.4f;  // Check thickness, height and footprint to exclude the cart shelves.
        }, nullptr);  // Finish the shape test and store the resulting index.
    if (paperIndex >= 0) {  // A nonnegative index identifies the new paper object.
        // El kalam beta3 el doctor byetkteb 3ala el wara2a nafsaha (ma3 dam)
        applyNotesToPaper(scene, paperIndex);  // Apply the readable note to the separated sheet.
        ++ready;  // Count the usable paper.
    } else {
        std::cerr << "InteractiveProps: cart top paper not found\n";
    }

    if (buildBloodyDrawer(scene))  // Prepare the drawer independently from the rest of the desk.
        ++ready;  // Count the drawer on success.

    // The office chair is already centered by the node loader, so it spins in place.
    if (findObject(scene.info, CHAIR_ID) >= 0)  // The node loader already centred the chair, so only check its ID.
        ++ready;  // Count the existing chair as the fourth target.
    return ready;  // Scene2 compares this count with the number of configured records.
}

// [PHONE2] Green phone vibrates (rings) until it is picked up.
void updateRingingPhone(SceneInfo& scene, const AppState& app, float timeSec)  // Animate the phone base and handset in their resting layout.
{
    const int baseIndex = findObject(scene, PHONE2_BASE_ID);
    const int handsetIndex = findObject(scene, PHONE2_HANDSET_ID);
    if (baseIndex < 0 || handsetIndex < 0)
        return;
    SceneObject& base = scene.objects[baseIndex];
    SceneObject& handset = scene.objects[handsetIndex];

    const bool inHand = app.activeScene == SceneId::Scene2 && app.interaction.active
        && app.interaction.objectIndex == handsetIndex;

    // Ring pattern: 1.4 s vibrating, 1 s quiet, repeat. Lama el player masek el sama3a, yeskot.
    const bool ringing = !inHand && std::fmod(timeSec, 2.4f) < 1.4f;
    glm::vec3 shake(0.0f), tilt(0.0f);
    if (ringing) {
        shake = glm::vec3(0.006f * std::sin(timeSec * 95.0f),
                          0.004f * std::fabs(std::sin(timeSec * 60.0f)),
                          0.006f * std::cos(timeSec * 83.0f));
        tilt = glm::vec3(0.0f, 0.0f, 2.5f * std::sin(timeSec * 70.0f));
    }
    base.animPositionOffset = shake;
    base.animRotationOffsetDeg = tilt;
    if (!inHand) {
        // El sama3a btnot shewaya fo2 el base ka2enaha betrenn
        const float hop = ringing ? 0.006f * std::fabs(std::sin(timeSec * 47.0f)) : 0.0f;
        handset.animPositionOffset = shake + glm::vec3(0.0f, hop, 0.0f);
        handset.animRotationOffsetDeg = tilt;
    }
}

// [PAPER] THE TEXT WRITTEN ON THE PAPER (edit the lines here; max 36 characters per line).
const std::vector<std::string>& doctorNoteLines()
{
    // Uppercase only (UI pixel font). Max 36 characters per line so it fits the paper sheet.
    static const std::vector<std::string> lines = {
        "DR. HALIM - NIGHT NOTES",
        "WARD 2 - OCT 13, 03:40",
        "",
        "PATIENT IN BED 4 STILL REFUSES TO",
        "SLEEP. SHE SAYS SOMEONE STANDS AT",
        "THE FOOT OF HER BED EVERY NIGHT",
        "AND WHISPERS HER NAME. NO ONE ELSE",
        "IS ON THE WARD. PULSE 140, PUPILS",
        "DILATED, SCRATCH MARKS ON BOTH",
        "ARMS. SEDATED HER AGAIN.",
        "",
        "THE PHONE IN THE OFFICE KEEPS",
        "RINGING, BUT THE LINE WAS CUT",
        "WEEKS AGO.",
        "",
        "03:55 - THE TOOLS IN MY DESK",
        "DRAWER ARE COVERED IN BLOOD. I DID",
        "NOT USE THEM. MY CHAIR TURNS ON",
        "ITS OWN WHEN I LOOK AWAY.",
        "",
        "IF ANYONE FINDS THIS NOTE, DO NOT",
        "ANSWER THE PHONE. DO NOT LET IT",
        "SAY YOUR NAME.",
    };
    return lines;
}

// [FAN] Spin the 4 ceiling fans while fanOn (speeds up / slows down smoothly).
void updateFans(SceneInfo& scene, bool fanOn, float deltaTime)
{
    // El fan btesra3 w tehda tadreegan badal ma te2af fag2a
    const float target = fanOn ? FAN_MAX_SPEED_DEG : 0.0f;
    if (s_fanSpeedDeg < target)
        s_fanSpeedDeg = std::fmin(target, s_fanSpeedDeg + FAN_ACCEL_DEG * deltaTime);
    else
        s_fanSpeedDeg = std::fmax(target, s_fanSpeedDeg - FAN_ACCEL_DEG * deltaTime);

    for (SceneObject& object : scene.objects) {
        if (object.id != FAN_PART_ID)
            continue;
        object.spinAngleDeg = std::fmod(object.spinAngleDeg + s_fanSpeedDeg * deltaTime, 360.0f);
    }
}

// [COMPUTER] Build the screen images + the screen quad once at start-up.
bool initScreen()
{
    const unsigned char black[3] = { 0, 0, 0 };
    s_blackTexture = uploadTexture(black, 1, 1);
    const Image boot = makeBootImage();
    s_bootTexture = uploadTexture(boot.pixels.data(), SCREEN_W, SCREEN_H);
    const Image desktop = makeDesktopImage();
    s_desktopTexture = uploadTexture(desktop.pixels.data(), SCREEN_W, SCREEN_H);
    for (int i = 0; i < 2; ++i) {
        const Image scare = makeScareImage(i);
        s_scareTexture[i] = uploadTexture(scare.pixels.data(), SCREEN_W, SCREEN_H);
    }

    // Quad on the screen glass, facing +Z in monitor space. UV (0,0) = bottom-left.
    std::vector<Vertex> vertices(4);
    const glm::vec3 normal(0.0f, 0.0f, 1.0f);
    vertices[0] = { glm::vec3(SCREEN_LEFT, SCREEN_BOTTOM, SCREEN_Z), normal, glm::vec2(0.0f, 0.0f) };
    vertices[1] = { glm::vec3(SCREEN_RIGHT, SCREEN_BOTTOM, SCREEN_Z), normal, glm::vec2(1.0f, 0.0f) };
    vertices[2] = { glm::vec3(SCREEN_RIGHT, SCREEN_TOP, SCREEN_Z), normal, glm::vec2(1.0f, 1.0f) };
    vertices[3] = { glm::vec3(SCREEN_LEFT, SCREEN_TOP, SCREEN_Z), normal, glm::vec2(0.0f, 1.0f) };
    std::vector<unsigned int> indices = { 0, 1, 2, 0, 2, 3 };
    std::vector<Texture> textures = { Texture{ s_blackTexture, "texture_diffuse", "<monitor-screen>" } };
    s_screenMesh = std::make_unique<Mesh>(vertices, indices, textures);

    return s_blackTexture != 0 && s_bootTexture != 0 && s_desktopTexture != 0;
}

void shutdownScreen()
{
    const unsigned int textures[5] = { s_blackTexture, s_bootTexture, s_desktopTexture,
                                       s_scareTexture[0], s_scareTexture[1] };
    for (unsigned int texture : textures)
        if (texture != 0)
            glDeleteTextures(1, &texture);
    s_blackTexture = s_bootTexture = s_desktopTexture = 0;
    s_scareTexture[0] = s_scareTexture[1] = 0;
    s_screenMesh.reset();
}

// [COMPUTER] [911] Which image the monitor shows: off / boot / desktop / scare message (+ flicker).
void drawMonitorScreen(Shader& shader, const SceneInfo& scene, const AppState& app)
{
    if (!s_screenMesh)
        return;

    for (int i = 0; i < static_cast<int>(scene.objects.size()); ++i) {
        const SceneObject& monitor = scene.objects[i];
        if (monitor.id != MONITOR_ID)
            continue;

        // progress: 0 = off, 1 = desktop. Ba3d E tany byenzel tany (shutdown).
        float progress = 0.0f;
        if (app.interaction.active && app.interaction.objectIndex == i
            && app.interaction.activeType == AnimationType::MonitorPower)
            progress = app.interaction.progress;

        // Off -> boot logo -> desktop. Brightness fades in so it looks like it powers on.
        unsigned int screenTexture = s_blackTexture;
        float brightness = 1.0f;
        if (progress >= 0.6f) {
            screenTexture = s_desktopTexture;
        } else if (progress >= 0.25f) {
            screenTexture = s_bootTexture;
            brightness = std::fmin(1.0f, (progress - 0.25f) / 0.1f);
        }
        // 911 scare: el message byenbed w byet3'ayar ben normal w glitched besor3a
        if (app.scare.stage == 2) {
            screenTexture = s_scareTexture[static_cast<int>(app.scare.timer * 12.0f) % 2];
            brightness = 0.75f + 0.5f * std::fabs(std::sin(app.scare.timer * 37.0f));
        }
        s_screenMesh->textures[0].id = screenTexture;

        shader.setMat4("model", objectMatrix(monitor));
        shader.setVec3("objectTint", glm::vec3(brightness));
        s_screenMesh->Draw(shader);
    }
}

} // namespace InteractiveProps
