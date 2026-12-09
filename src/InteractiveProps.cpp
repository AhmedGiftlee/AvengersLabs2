#include "InteractiveProps.h"

#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <tuple>
#include <utility>
#include <vector>

namespace InteractiveProps {

const char* const FAN_PART_ID = "fan_cylinder_008";
const char* const MONITOR_ID = "computer_monitor";
const char* const PHONE_BASE_ID = "reception_phone_cube_020";
const char* const PHONE_HANDSET_ID = "reception_phone_handset";
const char* const DOOR_ID = "door_cube_013";

namespace {
    // ---- Fans ----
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

    // ---- Splitting one loaded model into separately moving pieces ----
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
        for (size_t m = 0; m < source.meshes.size(); ++m) {
            const Mesh& mesh = source.meshes[m];
            MeshPiece piece;
            piece.textures = mesh.textures;
            std::vector<int> newIndex(mesh.vertices.size(), -1);
            for (size_t t = 0; t * 3 + 2 < mesh.indices.size(); ++t) {
                if (!keep(m, t))
                    continue;
                // Nensa5 el triangle w ne3mel remap lel indices
                for (int k = 0; k < 3; ++k) {
                    const unsigned int oldIndex = mesh.indices[t * 3 + k];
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
            for (Vertex& v : piece.vertices)
                v.Position -= center;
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
        auto find = [&](int a) {
            while (parent[a] != a) {
                parent[a] = parent[parent[a]];
                a = parent[a];
            }
            return a;
        };
        auto join = [&](int a, int b) {
            a = find(a);
            b = find(b);
            if (a != b)
                parent[b] = a;
        };

        std::map<std::tuple<long, long, long>, int> firstAtPosition;
        for (size_t i = 0; i < mesh.vertices.size(); ++i) {
            const glm::vec3 p = mesh.vertices[i].Position * 10000.0f;
            const auto key = std::make_tuple(std::lround(p.x), std::lround(p.y), std::lround(p.z));
            auto found = firstAtPosition.find(key);
            if (found != firstAtPosition.end())
                join(found->second, static_cast<int>(i));
            else
                firstAtPosition[key] = static_cast<int>(i);
        }
        for (size_t t = 0; t * 3 + 2 < mesh.indices.size(); ++t) {
            join(mesh.indices[t * 3], mesh.indices[t * 3 + 1]);
            join(mesh.indices[t * 3], mesh.indices[t * 3 + 2]);
        }

        std::vector<int> groups(mesh.indices.size() / 3);
        for (size_t t = 0; t < groups.size(); ++t)
            groups[t] = find(mesh.indices[t * 3]);
        return groups;
    }

    int findObject(const SceneInfo& scene, const std::string& id)
    {
        for (int i = 0; i < static_cast<int>(scene.objects.size()); ++i)
            if (scene.objects[i].id == id)
                return i;
        return -1;
    }

    // ---- Monitor screen ----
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

    // Simple RGB image where row 0 is the BOTTOM (same as OpenGL texture rows).
    struct Image {
        std::vector<unsigned char> pixels;
        Image() : pixels(static_cast<size_t>(SCREEN_W * SCREEN_H * 3), 0) {}

        void put(int x, int y, int r, int g, int b)
        {
            if (x < 0 || y < 0 || x >= SCREEN_W || y >= SCREEN_H)
                return;
            const size_t i = static_cast<size_t>((y * SCREEN_W + x) * 3);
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
    void drawWindowsLogo(Image& image, int cx, int cy, int pane, int gap, int r, int g, int b)
    {
        image.fillRect(cx - gap / 2 - pane, cy + gap / 2, cx - gap / 2, cy + gap / 2 + pane, r, g, b);
        image.fillRect(cx + gap / 2, cy + gap / 2, cx + gap / 2 + pane, cy + gap / 2 + pane, r, g, b);
        image.fillRect(cx - gap / 2 - pane, cy - gap / 2 - pane, cx - gap / 2, cy - gap / 2, r, g, b);
        image.fillRect(cx + gap / 2, cy - gap / 2 - pane, cx + gap / 2 + pane, cy - gap / 2, r, g, b);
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

    Image makeDesktopImage()
    {
        Image image;

        // Wallpaper: dark blue at the bottom -> lighter blue at the top, with a soft glow.
        for (int y = 0; y < SCREEN_H; ++y) {
            for (int x = 0; x < SCREEN_W; ++x) {
                const float k = static_cast<float>(y) / SCREEN_H;
                const float dx = (x - SCREEN_W * 0.5f) / SCREEN_W;
                const float dy = (y - SCREEN_H * 0.55f) / SCREEN_H;
                const float glow = std::fmax(0.0f, 1.0f - std::sqrt(dx * dx + dy * dy) * 2.2f);
                image.put(x, y,
                          static_cast<int>(10 + 60 * glow),
                          static_cast<int>(40 + 70 * k + 90 * glow),
                          static_cast<int>(110 + 90 * k + 60 * glow));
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
        glm::mat4 m(1.0f);
        m = glm::translate(m, pos);
        m = glm::rotate(m, glm::radians(rot.y), glm::vec3(0.0f, 1.0f, 0.0f));
        m = glm::rotate(m, glm::radians(rot.x), glm::vec3(1.0f, 0.0f, 0.0f));
        m = glm::rotate(m, glm::radians(rot.z), glm::vec3(0.0f, 0.0f, 1.0f));
        return glm::scale(m, scl);
    }
}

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
        std::vector<MeshPiece> pieces = collectTriangles(source, [&](size_t m, size_t t) {
            return fanGroupFor(triangleCentroid(source.meshes[m], t)) == fan;
        });

        // El hub (el rod elly fo2) howa el vertices elly a3la men el blades.
        // Center el hub = el axis elly el fan btlef 7awaleh.
        glm::vec2 hubMin(1e9f), hubMax(-1e9f);
        for (const MeshPiece& piece : pieces) {
            for (const Vertex& v : piece.vertices) {
                if (v.Position.y > 0.25f) {
                    hubMin = glm::min(hubMin, glm::vec2(v.Position.x, v.Position.z));
                    hubMax = glm::max(hubMax, glm::vec2(v.Position.x, v.Position.z));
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

void splitPhoneHandset(LoadedScene& scene)
{
    const int phoneObjectIndex = findObject(scene.info, PHONE_BASE_ID);
    if (phoneObjectIndex < 0) {
        std::cerr << "InteractiveProps: reception phone not found\n";
        return;
    }
    const SceneObject phoneBase = scene.info.objects[phoneObjectIndex];
    const Model& source = *scene.models[phoneBase.modelIndex];

    // El phone kolo part wa7ed: el base howa akbar 7etta, w el handset (el sama3a
    // el soda) tany akbar 7etta. El zoraar (keys) as3'ar menhom.
    std::vector<std::vector<int>> groups;
    std::map<std::pair<size_t, int>, int> triangleCount;
    for (size_t m = 0; m < source.meshes.size(); ++m) {
        groups.push_back(connectedGroups(source.meshes[m]));
        for (int group : groups.back())
            ++triangleCount[std::make_pair(m, group)];
    }
    std::vector<std::pair<int, std::pair<size_t, int>>> bySize;
    for (const auto& entry : triangleCount)
        bySize.push_back(std::make_pair(entry.second, entry.first));
    std::sort(bySize.begin(), bySize.end(),
              [](const auto& a, const auto& b) { return a.first > b.first; });
    if (bySize.size() < 2) {
        std::cerr << "InteractiveProps: phone handset not found; phone stays one piece\n";
        return;
    }
    const std::pair<size_t, int> handset = bySize[1].second;
    auto isHandset = [&](size_t m, size_t t) {
        return m == handset.first && groups[m][t] == handset.second;
    };

    std::vector<MeshPiece> handsetPieces = collectTriangles(source, isHandset);
    std::vector<MeshPiece> basePieces = collectTriangles(source, [&](size_t m, size_t t) {
        return !isHandset(m, t);
    });

    // El handset yelef 7awalen el center beta3o (bounding-box center)
    glm::vec3 minP(1e9f), maxP(-1e9f);
    for (const MeshPiece& piece : handsetPieces) {
        for (const Vertex& v : piece.vertices) {
            minP = glm::min(minP, v.Position);
            maxP = glm::max(maxP, v.Position);
        }
    }
    const glm::vec3 handsetCenter = (minP + maxP) * 0.5f;
    recenterPieces(handsetPieces, handsetCenter);

    // Base: same object, new model without the handset
    scene.info.objects[phoneObjectIndex].modelIndex = static_cast<int>(scene.models.size());
    scene.models.push_back(modelFromPieces(source, basePieces));

    SceneObject handsetObject = phoneBase;
    handsetObject.id = PHONE_HANDSET_ID;
    handsetObject.modelIndex = static_cast<int>(scene.models.size());
    handsetObject.basePosition = phoneBase.basePosition + handsetCenter;
    scene.models.push_back(modelFromPieces(source, handsetPieces));
    scene.info.objects.push_back(handsetObject);
}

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
        for (const Vertex& v : piece.vertices) {
            minY = std::fmin(minY, v.Position.y);
            maxY = std::fmax(maxY, v.Position.y);
        }
        // El door body tool-ha 3 units; el handle as3'ar men 0.5 -> da el handle
        if (maxY - minY > 0.5f)
            continue;

        // Mirror z -> -z: el handle yerou7 lel edge el tany (el free edge, mesh el hinge)
        for (Vertex& v : piece.vertices) {
            v.Position.z = -v.Position.z;
            v.Normal.z = -v.Normal.z;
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

bool initScreen()
{
    const unsigned char black[3] = { 0, 0, 0 };
    s_blackTexture = uploadTexture(black, 1, 1);
    const Image boot = makeBootImage();
    s_bootTexture = uploadTexture(boot.pixels.data(), SCREEN_W, SCREEN_H);
    const Image desktop = makeDesktopImage();
    s_desktopTexture = uploadTexture(desktop.pixels.data(), SCREEN_W, SCREEN_H);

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
    const unsigned int textures[3] = { s_blackTexture, s_bootTexture, s_desktopTexture };
    for (unsigned int texture : textures)
        if (texture != 0)
            glDeleteTextures(1, &texture);
    s_blackTexture = s_bootTexture = s_desktopTexture = 0;
    s_screenMesh.reset();
}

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
        s_screenMesh->textures[0].id = screenTexture;

        shader.setMat4("model", objectMatrix(monitor));
        shader.setVec3("objectTint", glm::vec3(brightness));
        s_screenMesh->Draw(shader);
    }
}

} // namespace InteractiveProps
