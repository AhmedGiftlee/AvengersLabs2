#include "Collision.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>

namespace {
    Collision::PlayerSettings s_player{};
    Collision::CameraSettings s_camera{};
    std::vector<CollisionSolid> s_solids;
    bool s_diagnosticsEnabled = false;
    SceneId s_sceneId = SceneId::Scene1;
    std::string s_lastRejectedCollider;

    bool isFloorLike(const std::string& id)
    {
        return id.find("floor") != std::string::npos
            || id.find("carpet") != std::string::npos
            || id.find("foam") != std::string::npos
            || id.find("soil") != std::string::npos;
    }

    bool isCeilingOrOverhead(const std::string& id)
    {
        return id.find("ceiling") != std::string::npos
            || id.find("fan") != std::string::npos
            || id.find("light") != std::string::npos
            || id.find("cylinder_cylinder") != std::string::npos
            || id.find("circular_lights") != std::string::npos;
    }

    bool isDecoration(const std::string& id)
    {
        return id.find("twig") != std::string::npos
            || id.find("leaf") != std::string::npos
            || id.find("leaves") != std::string::npos
            || id.find("fiber") != std::string::npos
            || id.find("notice_pin") != std::string::npos
            || id.find("notice_paper") != std::string::npos
            || id.find("sheet") != std::string::npos
            || id.find("fluffy") != std::string::npos
            || id == "fan_switch"
            || id.find("phone") != std::string::npos
            || id.find("monitor") != std::string::npos
            || id.find("screen") != std::string::npos
            || id.find("clock") != std::string::npos
            || id.find("indoor_potted") != std::string::npos;
    }

    // Combined room shells must NOT become one giant AABB that fills the playable volume.
    bool isCombinedRoomShellId(const std::string& id)
    {
        return id == "wall_cube_008"
            || id == "operating_room"
            || id == "operating_room_shell";
    }

    bool shouldSkipObject(const std::string& id)
    {
        // Combined shells handled specially (slabs + per-mesh furniture).
        if (isCombinedRoomShellId(id))
            return true;
        if (isFloorLike(id) || isCeilingOrOverhead(id) || isDecoration(id))
            return true;
        return false;
    }

    // Same transform order as SceneSystem::drawObject so collision matches rendering.
    glm::mat4 objectWorldMatrix(const SceneObject& object)
    {
        const glm::vec3 pos = object.basePosition + object.animPositionOffset;
        const glm::vec3 rot = object.baseRotationDeg + object.animRotationOffsetDeg
            + glm::vec3(0.0f, object.spinAngleDeg, 0.0f);
        const glm::vec3 scl = object.baseScale + object.animScaleOffset;

        glm::mat4 m(1.0f);
        m = glm::translate(m, pos);
        m = glm::rotate(m, glm::radians(rot.y), glm::vec3(0.0f, 1.0f, 0.0f));
        m = glm::rotate(m, glm::radians(rot.x), glm::vec3(1.0f, 0.0f, 0.0f));
        m = glm::rotate(m, glm::radians(rot.z), glm::vec3(0.0f, 0.0f, 1.0f));
        m = glm::scale(m, scl);
        return m;
    }

    void expandAabb(Aabb& box, const glm::vec3& p)
    {
        box.min = glm::min(box.min, p);
        box.max = glm::max(box.max, p);
    }

    Aabb aabbFromLocalCorners(const glm::vec3& localMin, const glm::vec3& localMax,
                              const glm::mat4& world)
    {
        Aabb out;
        out.min = glm::vec3(std::numeric_limits<float>::max());
        out.max = glm::vec3(std::numeric_limits<float>::lowest());
        for (int i = 0; i < 8; ++i) {
            const glm::vec3 corner(
                (i & 1) ? localMax.x : localMin.x,
                (i & 2) ? localMax.y : localMin.y,
                (i & 4) ? localMax.z : localMin.z);
            expandAabb(out, glm::vec3(world * glm::vec4(corner, 1.0f)));
        }
        return out;
    }

    Aabb meshLocalAabb(const Mesh& mesh)
    {
        Aabb box;
        box.min = glm::vec3(std::numeric_limits<float>::max());
        box.max = glm::vec3(std::numeric_limits<float>::lowest());
        if (mesh.vertices.empty()) {
            box.min = box.max = glm::vec3(0.0f);
            return box;
        }
        for (const Vertex& v : mesh.vertices)
            expandAabb(box, v.Position);
        return box;
    }

    // Four thin wall slabs along SceneBounds — playable interior stays empty.
    void appendWallSlabs(const SceneBounds& bounds, std::vector<CollisionSolid>& out)
    {
        const float t = 0.30f;
        const float y0 = -1.2f;
        const float y1 = 3.2f;
        const float x0 = bounds.minX;
        const float x1 = bounds.maxX;
        const float z0 = bounds.minZ;
        const float z1 = bounds.maxZ;

        auto add = [&](const glm::vec3& mn, const glm::vec3& mx, const char* id) {
            CollisionSolid s;
            s.world.min = mn;
            s.world.max = mx;
            s.objectId = id;
            s.architecture = true;
            out.push_back(s);
        };

        // Hena bn3mel 4 walls men el SceneBounds (mesh shell AABB kan hyamlah el room)
        add(glm::vec3(x0 - t, y0, z0), glm::vec3(x0 + t, y1, z1), "wall_slab_-X");
        add(glm::vec3(x1 - t, y0, z0), glm::vec3(x1 + t, y1, z1), "wall_slab_+X");
        add(glm::vec3(x0, y0, z0 - t), glm::vec3(x1, y1, z0 + t), "wall_slab_-Z");
        add(glm::vec3(x0, y0, z1 - t), glm::vec3(x1, y1, z1 + t), "wall_slab_+Z");
    }

    // Walking body band — furniture must reach into this band (not just clip the head).
    bool overlapsWalkHeightBand(const Aabb& box, float feetY)
    {
        const float bandMin = feetY + 0.05f;
        const float bandMax = feetY + 1.10f; // up to ~chest; hanging lamps stay out
        return box.max.y >= bandMin && box.min.y <= bandMax;
    }

    // Tiny shrink so the player does not stick flush in surfaces.
    Aabb shrinkPlayerBox(const Aabb& box)
    {
        Aabb out = box;
        const float s = s_player.skin;
        out.min.x += s;
        out.min.z += s;
        out.max.x -= s;
        out.max.z -= s;
        if (out.min.x > out.max.x) {
            const float m = 0.5f * (out.min.x + out.max.x);
            out.min.x = out.max.x = m;
        }
        if (out.min.z > out.max.z) {
            const float m = 0.5f * (out.min.z + out.max.z);
            out.min.z = out.max.z = m;
        }
        return out;
    }

    float xzPenetrationScore(const Aabb& playerBox, const std::vector<CollisionSolid>& boxes)
    {
        const Aabb test = shrinkPlayerBox(playerBox);
        float score = 0.0f;
        for (const CollisionSolid& solid : boxes) {
            if (!solid.world.valid() || !Collision::aabbOverlap(test, solid.world))
                continue;
            const float ox = std::min(test.max.x - solid.world.min.x,
                                      solid.world.max.x - test.min.x);
            const float oz = std::min(test.max.z - solid.world.min.z,
                                      solid.world.max.z - test.min.z);
            score += std::max(0.0f, std::min(ox, oz));
        }
        return score;
    }

    // Bna5od bounding box lel furniture bas, mesh lel room kolaha.
    bool isFurnitureSizedMesh(const Aabb& world, const SceneBounds& bounds, float feetY)
    {
        if (!world.valid())
            return false;
        if (!overlapsWalkHeightBand(world, feetY))
            return false;

        const glm::vec3 span = world.size();
        const float roomX = bounds.maxX - bounds.minX;
        const float roomZ = bounds.maxZ - bounds.minZ;

        // Whole-room shells / floors / ceilings
        if (span.x > roomX * 0.85f && span.z > roomZ * 0.85f)
            return false;

        // Thin floor slab
        if (span.y < 0.12f && world.max.y < feetY + 0.25f)
            return false;

        // Overhead-only geometry (surgical lamps / hanging gear above chest height)
        if (world.min.y >= feetY + 1.10f)
            return false;

        // Tiny debris / bolts
        if (span.x * span.z < 0.035f && span.y < 0.35f)
            return false;

        // Long wall-panel strips already covered by slabs (very thin + room-long)
        if (span.x > roomX * 0.80f && span.z < 0.35f)
            return false;
        if (span.z > roomZ * 0.80f && span.x < 0.35f)
            return false;

        // Keep mid-sized solids (tables, cabinets, beds, equipment)
        return true;
    }

    void appendPerMeshFurniture(const LoadedScene& scene, const SceneObject& object,
                                float feetY, std::vector<CollisionSolid>& out,
                                bool keepOverheadForCamera = false)
    {
        if (object.modelIndex < 0 || object.modelIndex >= static_cast<int>(scene.models.size()))
            return;
        const Model* model = scene.models[object.modelIndex].get();
        if (!model)
            return;

        const glm::mat4 M = objectWorldMatrix(object);
        int meshIndex = 0;
        for (const Mesh& mesh : model->meshes) {
            const Aabb local = meshLocalAabb(mesh);
            const Aabb world = aabbFromLocalCorners(local.min, local.max, M);
            ++meshIndex;
            if (!world.valid() || (!keepOverheadForCamera
                && !isFurnitureSizedMesh(world, scene.info.bounds, feetY)))
                continue;

            CollisionSolid solid;
            solid.world = world;
            solid.objectId = object.id + "_mesh_" + std::to_string(meshIndex - 1);
            solid.architecture = false;
            out.push_back(solid);
        }
    }

    void appendReceptionSections(const LoadedScene& scene, const SceneObject& object,
                                 std::vector<CollisionSolid>& out)
    {
        if (object.modelIndex < 0 || object.modelIndex >= static_cast<int>(scene.models.size())
            || !scene.models[object.modelIndex] || scene.models[object.modelIndex]->meshes.empty())
            return;

        // El reception mesh U-shaped; box wa7ed kan bey2fel el fat7atein.
        // El arkam local men reception_cube_001.obj; nafs model matrix lel render w animation.
        struct Section { const char* name; glm::vec3 min; glm::vec3 max; };
        const Section sections[] = {
            {"center", {1.004775f, -0.754112f, -0.921892f}, {3.004775f, 0.754112f, 1.078108f}},
            {"north_front", {0.612904f, -0.754112f, 2.235382f}, {3.004775f, 0.754112f, 4.176397f}},
            {"north_back", {-3.004775f, -0.754112f, 2.627253f}, {0.612904f, 0.754112f, 4.176397f}},
            {"south_front", {0.612904f, -0.754112f, -4.176397f}, {3.004775f, 0.754112f, -2.575833f}},
            // El front counter bayban continuous gamb el phone; ma-nseebsh fat7a hena.
            {"south_front_bridge", {1.004775f, -0.754112f, -2.575833f}, {3.004775f, 0.754112f, -0.921892f}},
            // El south back feeh fat7a ben x=-2.640270 w x=-1.052072.
            {"south_back_west", {-3.004775f, -0.754112f, -4.176397f}, {-2.640270f, 0.754112f, -2.967704f}},
            {"south_back_east", {-1.052072f, -0.754112f, -4.176397f}, {0.612904f, 0.754112f, -2.967704f}},
        };
        const glm::mat4 world = objectWorldMatrix(object);
        for (const Section& section : sections) {
            CollisionSolid solid;
            solid.world = aabbFromLocalCorners(section.min, section.max, world);
            solid.objectId = object.id + "#" + section.name;
            out.push_back(solid);
        }
    }

    void appendWaitingChairRows(const SceneObject& object, std::vector<CollisionSolid>& out)
    {
        // El chairs OBJ feeh rowen beinolhom mamarr; el box el kbeer kan bey2felo.
        const float rowMinZ[] = {-2.3571455f, 1.2669785f};
        const float rowMaxZ[] = {-1.2669775f, 2.3571455f};
        const glm::mat4 world = objectWorldMatrix(object);
        for (int i = 0; i < 2; ++i) {
            CollisionSolid solid;
            solid.world = aabbFromLocalCorners(
                glm::vec3(-2.386152f, -0.747266f, rowMinZ[i]),
                glm::vec3(2.386152f, 0.747266f, rowMaxZ[i]), world);
            solid.objectId = object.id + "#row_" + std::to_string(i);
            out.push_back(solid);
        }
    }

    const CollisionSolid* firstOverlappingSolid(const Aabb& playerBox,
                                               const std::vector<CollisionSolid>& boxes)
    {
        const Aabb test = shrinkPlayerBox(playerBox);
        for (const CollisionSolid& solid : boxes) {
            if (solid.world.valid() && Collision::aabbOverlap(test, solid.world))
                return &solid;
        }
        return nullptr;
    }

    void logRejectedMove(const char* axis, const glm::vec3& playerPosition,
                         const glm::vec3& step, const CollisionSolid* solid)
    {
        if (!s_diagnosticsEnabled || !solid)
            return;
        const std::string key = std::to_string(static_cast<int>(s_sceneId)) + solid->objectId + axis;
        if (key == s_lastRejectedCollider)
            return;
        s_lastRejectedCollider = key;
        const Aabb& b = solid->world;
        std::cout << "Collision reject scene=" << (s_sceneId == SceneId::Scene1 ? 1 : 2)
                  << " object=" << solid->objectId << " axis=" << axis
                  << " min=(" << b.min.x << ',' << b.min.y << ',' << b.min.z << ')'
                  << " max=(" << b.max.x << ',' << b.max.y << ',' << b.max.z << ')'
                  << " player=(" << playerPosition.x << ',' << playerPosition.y << ',' << playerPosition.z << ')'
                  << " move=(" << step.x << ',' << step.y << ',' << step.z << ")\n";
    }

    glm::vec3 pushPointOutsideAabb(const glm::vec3& p, const Aabb& box, float margin)
    {
        // Push along the axis with the smallest escape distance.
        const float dxMin = p.x - box.min.x;
        const float dxMax = box.max.x - p.x;
        const float dyMin = p.y - box.min.y;
        const float dyMax = box.max.y - p.y;
        const float dzMin = p.z - box.min.z;
        const float dzMax = box.max.z - p.z;

        const float best = std::min({dxMin, dxMax, dyMin, dyMax, dzMin, dzMax});
        glm::vec3 out = p;
        if (best == dxMin) out.x = box.min.x - margin;
        else if (best == dxMax) out.x = box.max.x + margin;
        else if (best == dyMin) out.y = box.min.y - margin;
        else if (best == dyMax) out.y = box.max.y + margin;
        else if (best == dzMin) out.z = box.min.z - margin;
        else out.z = box.max.z + margin;
        return out;
    }

    bool pointInsideAnySolid(const glm::vec3& p, const std::vector<CollisionSolid>& boxes)
    {
        for (const CollisionSolid& solid : boxes) {
            if (solid.world.valid() && Collision::pointInsideAabb(p, solid.world))
                return true;
        }
        return false;
    }

    glm::vec3 pushOutOfAllSolids(glm::vec3 p, const std::vector<CollisionSolid>& boxes, float margin)
    {
        for (int pass = 0; pass < 6; ++pass) {
            bool moved = false;
            for (const CollisionSolid& solid : boxes) {
                if (!solid.world.valid())
                    continue;
                if (!Collision::pointInsideAabb(p, solid.world))
                    continue;
                p = pushPointOutsideAabb(p, solid.world, margin);
                moved = true;
            }
            if (!moved)
                break;
        }
        return p;
    }

    // Eye must be finite, outside every solid, and not coincident with the look-at focus.
    bool isUsableCameraEye(const glm::vec3& eye, const glm::vec3& focus,
                           const std::vector<CollisionSolid>& boxes)
    {
        if (!std::isfinite(eye.x) || !std::isfinite(eye.y) || !std::isfinite(eye.z))
            return false;
        if (pointInsideAnySolid(eye, boxes))
            return false;
        if (glm::length(eye - focus) < 1e-4f)
            return false;
        return true;
    }

    // Deterministic zero-space / trapped fallbacks — EVERY candidate is validated.
    // El fallback el 2adeem (focus + 0.001*dir) kan byed5ol gowa el 7eeta men 8er check.
    glm::vec3 findValidatedFallbackEye(const glm::vec3& focus, const glm::vec3& boomDir,
                                       const std::vector<CollisionSolid>& boxes)
    {
        const float sep = s_camera.lookAtEpsilon;
        const float margin = 0.08f;
        glm::vec3 up(0.0f, 1.0f, 0.0f);
        glm::vec3 side = glm::cross(boomDir, up);
        if (glm::dot(side, side) < 1e-10f)
            side = glm::cross(boomDir, glm::vec3(1.0f, 0.0f, 0.0f));
        if (glm::dot(side, side) < 1e-10f)
            side = glm::vec3(1.0f, 0.0f, 0.0f);
        else
            side = glm::normalize(side);

        // Ordered alternatives: opposite boom (FP-style), lateral, vertical, then push-out.
        const glm::vec3 candidates[] = {
            focus - boomDir * sep,
            focus - boomDir * (sep * 0.5f),
            focus + side * sep,
            focus - side * sep,
            focus + up * sep,
            focus - up * sep,
            focus + (-boomDir + up) * (sep * 0.707f),
            focus + (side + up) * (sep * 0.707f),
            focus + (-side + up) * (sep * 0.707f),
        };
        for (const glm::vec3& cand : candidates) {
            if (isUsableCameraEye(cand, focus, boxes))
                return cand;
        }

        // Focus (or nearby) may be inside a solid — push out, then re-offset.
        const glm::vec3 freed = pushOutOfAllSolids(focus, boxes, margin);
        if (isUsableCameraEye(freed, focus, boxes))
            return freed;

        const glm::vec3 afterPush[] = {
            freed - boomDir * sep,
            freed + boomDir * sep,
            freed + side * sep,
            freed - side * sep,
            freed + up * sep,
            freed - up * sep,
        };
        for (const glm::vec3& cand : afterPush) {
            const glm::vec3 safeCand = pushOutOfAllSolids(cand, boxes, margin);
            if (isUsableCameraEye(safeCand, focus, boxes))
                return safeCand;
        }

        // Last documented attempt: axis nudges from freed point (still validated).
        // Limitation: if geometry fully encloses the focus with no exterior sample
        // in this small set, we still refuse an unchecked penetrating eye.
        const float step = sep;
        const glm::vec3 axes[] = {
            glm::vec3(step, 0, 0), glm::vec3(-step, 0, 0),
            glm::vec3(0, step, 0), glm::vec3(0, -step, 0),
            glm::vec3(0, 0, step), glm::vec3(0, 0, -step),
        };
        for (const glm::vec3& off : axes) {
            const glm::vec3 cand = pushOutOfAllSolids(freed + off, boxes, margin);
            if (isUsableCameraEye(cand, focus, boxes))
                return cand;
        }

        // Aggressive opposite-boom escape from the pushed point (still validated).
        glm::vec3 escape = freed;
        for (int i = 0; i < 12; ++i) {
            const float dist = 0.05f * static_cast<float>(i + 1);
            escape = pushOutOfAllSolids(freed - boomDir * dist, boxes, margin);
            if (isUsableCameraEye(escape, focus, boxes))
                return escape;
            escape = pushOutOfAllSolids(freed + side * dist, boxes, margin);
            if (isUsableCameraEye(escape, focus, boxes))
                return escape;
            escape = pushOutOfAllSolids(freed - side * dist, boxes, margin);
            if (isUsableCameraEye(escape, focus, boxes))
                return escape;
        }

        // Documented limitation: search budget exhausted.
        // Only return a point that is outside every solid; never an unchecked penetrator.
        if (isUsableCameraEye(freed, focus, boxes))
            return freed;
        if (!pointInsideAnySolid(freed, boxes) && std::isfinite(freed.x)) {
            // Outside but coincident with focus — separate without re-entering solids.
            for (float d : {0.05f, 0.1f, 0.2f, 0.4f}) {
                const glm::vec3 sepCand = freed - boomDir * d;
                if (isUsableCameraEye(sepCand, focus, boxes))
                    return sepCand;
            }
        }
        if (!pointInsideAnySolid(focus, boxes) && std::isfinite(focus.x)) {
            for (float d : {0.05f, 0.1f, 0.2f}) {
                const glm::vec3 sepCand = focus - boomDir * d;
                if (isUsableCameraEye(sepCand, focus, boxes))
                    return sepCand;
            }
        }
        // Extreme enclosure: return freed if outside, else focus if outside.
        // If both are inside, keep searching one more push wave (must still be outside).
        escape = pushOutOfAllSolids(freed - boomDir * 1.0f, boxes, margin);
        if (!pointInsideAnySolid(escape, boxes) && std::isfinite(escape.x))
            return escape;
        if (!pointInsideAnySolid(freed, boxes) && std::isfinite(freed.x))
            return freed;
        if (!pointInsideAnySolid(focus, boxes) && std::isfinite(focus.x))
            return focus;
        // Truly enclosed — return the pushed point (best effort) after final push-out pass.
        // Limitation: may still be inside if boxes nest with no exterior in budget.
        return pushOutOfAllSolids(focus, boxes, margin);
    }
}

namespace Collision {

PlayerSettings& playerSettings() { return s_player; }
CameraSettings& cameraSettings() { return s_camera; }

const std::vector<CollisionSolid>& solids() { return s_solids; }

void setDiagnosticsEnabled(bool enabled)
{
    s_diagnosticsEnabled = enabled;
    s_lastRejectedCollider.clear();
}

void replaceSolidsForTest(std::vector<CollisionSolid> boxes)
{
    s_solids = std::move(boxes);
}

Aabb playerAabbAt(const glm::vec3& feetPosition)
{
    Aabb box;
    box.min = glm::vec3(feetPosition.x - s_player.radius,
                        feetPosition.y,
                        feetPosition.z - s_player.radius);
    box.max = glm::vec3(feetPosition.x + s_player.radius,
                        feetPosition.y + s_player.height,
                        feetPosition.z + s_player.radius);
    return box;
}

bool aabbOverlap(const Aabb& a, const Aabb& b)
{
    return a.min.x <= b.max.x && a.max.x >= b.min.x
        && a.min.y <= b.max.y && a.max.y >= b.min.y
        && a.min.z <= b.max.z && a.max.z >= b.min.z;
}

bool pointInsideAabb(const glm::vec3& p, const Aabb& box)
{
    return p.x >= box.min.x && p.x <= box.max.x
        && p.y >= box.min.y && p.y <= box.max.y
        && p.z >= box.min.z && p.z <= box.max.z;
}

bool playerOverlapsSolids(const Aabb& playerBox, const std::vector<CollisionSolid>& boxes)
{
    const Aabb test = shrinkPlayerBox(playerBox);
    for (const CollisionSolid& solid : boxes) {
        if (!solid.world.valid())
            continue;
        if (aabbOverlap(test, solid.world))
            return true;
    }
    return false;
}

bool segmentHitsAabb(const glm::vec3& from, const glm::vec3& to,
                     const Aabb& box, float& tHit)
{
    // Classic slab method: P(t) = from + t*(to-from), t in [0,1].
    const glm::vec3 dir = to - from;
    float tMin = 0.0f;
    float tMax = 1.0f;

    for (int axis = 0; axis < 3; ++axis) {
        const float origin = from[axis];
        const float d = dir[axis];
        const float bMin = box.min[axis];
        const float bMax = box.max[axis];

        if (std::abs(d) < 1e-8f) {
            if (origin < bMin || origin > bMax)
                return false;
            continue;
        }

        float t1 = (bMin - origin) / d;
        float t2 = (bMax - origin) / d;
        if (t1 > t2)
            std::swap(t1, t2);
        tMin = std::max(tMin, t1);
        tMax = std::min(tMax, t2);
        if (tMin > tMax)
            return false;
    }

    tHit = tMin;
    return tMin >= 0.0f && tMin <= 1.0f;
}

Aabb computeObjectWorldAabb(const LoadedScene& scene, const SceneObject& object)
{
    Aabb world;
    world.min = glm::vec3(std::numeric_limits<float>::max());
    world.max = glm::vec3(std::numeric_limits<float>::lowest());

    if (object.modelIndex < 0 || object.modelIndex >= static_cast<int>(scene.models.size()))
        return world;
    const Model* model = scene.models[object.modelIndex].get();
    if (!model || model->meshes.empty())
        return world;

    const glm::mat4 M = objectWorldMatrix(object);
    for (const Mesh& mesh : model->meshes) {
        const Aabb local = meshLocalAabb(mesh);
        const Aabb part = aabbFromLocalCorners(local.min, local.max, M);
        world.min = glm::min(world.min, part.min);
        world.max = glm::max(world.max, part.max);
    }
    return world;
}

void rebuildSolids(const LoadedScene& scene)
{
    s_solids.clear();
    s_sceneId = scene.info.id;
    appendWallSlabs(scene.info.bounds, s_solids);

    const float feetY = scene.info.playerSpawn.y;

    for (const SceneObject& object : scene.info.objects) {
        if (object.id == "reception_cube_001") {
            appendReceptionSections(scene, object, s_solids);
            continue;
        }
        if (object.id == "chairs1_cube_003" || object.id == "chairs2_cube_005") {
            appendWaitingChairRows(object, s_solids);
            continue;
        }
        // Dr Room node 11: keep BOTH mesh boxes. The high part misses the player
        // vertically, but the third-person camera must still stop at it.
        if (object.id == "dr_room_node_11") {
            appendPerMeshFurniture(scene, object, feetY, s_solids, true);
            continue;
        }
        if (object.id == "operating_room" || object.id == "operating_room_shell") {
            appendPerMeshFurniture(scene, object, feetY, s_solids);
            continue;
        }
        // Scene1 wall shell stays slab-only (split furniture are separate objects).
        if (object.id == "wall_cube_008")
            continue;

        if (shouldSkipObject(object.id))
            continue;

        const Aabb world = computeObjectWorldAabb(scene, object);
        if (!world.valid())
            continue;
        if (!overlapsWalkHeightBand(world, feetY))
            continue;

        const glm::vec3 span = world.size();
        const float roomX = scene.info.bounds.maxX - scene.info.bounds.minX;
        const float roomZ = scene.info.bounds.maxZ - scene.info.bounds.minZ;
        if (span.x > roomX * 0.85f && span.z > roomZ * 0.85f)
            continue;

        CollisionSolid solid;
        solid.world = world;
        solid.objectId = object.id;
        solid.architecture = false;
        s_solids.push_back(solid);
    }
}

void movePlayer(PlayerState& player, const glm::vec3& worldMoveDir, float deltaTime,
                const SceneBounds& bounds,
                const std::vector<CollisionSolid>& boxes)
{
    if (glm::dot(worldMoveDir, worldMoveDir) < 1e-12f) {
        player.position.x = std::clamp(player.position.x, bounds.minX, bounds.maxX);
        player.position.z = std::clamp(player.position.z, bounds.minZ, bounds.maxZ);
        return;
    }

    // Hena bn7seb el makan el gedid abl ma n7arak el player.
    glm::vec3 step = worldMoveDir * player.moveSpeed * deltaTime;
    step.y = 0.0f;
    const float dist = glm::length(step);
    const int steps = std::max(1, static_cast<int>(std::ceil(dist / s_player.maxStepDistance)));
    const glm::vec3 sub = step / static_cast<float>(steps);

    for (int i = 0; i < steps; ++i) {
        const bool stuckNow = playerOverlapsSolids(playerAabbAt(player.position), boxes);
        const float penNow = stuckNow
            ? xzPenetrationScore(playerAabbAt(player.position), boxes) : 0.0f;

        // Bncheck X w Z lwa7dhom 3ashan el player yez7ala2 gamb el 7eeta.
        glm::vec3 tryPos = player.position;

        auto acceptAxis = [&](const glm::vec3& candidate) {
            if (!playerOverlapsSolids(playerAabbAt(candidate), boxes))
                return true;
            // Already overlapping (animated door / horror prop): only allow escape.
            if (!stuckNow)
                return false;
            return xzPenetrationScore(playerAabbAt(candidate), boxes) < penNow - 1e-5f;
        };

        tryPos.x += sub.x;
        if (!acceptAxis(tryPos)) {
            if (s_diagnosticsEnabled)
                logRejectedMove("X", player.position, sub,
                                firstOverlappingSolid(playerAabbAt(tryPos), boxes));
            // Law el player hy5bat fe object, bnman3 el movement fel direction di.
            tryPos.x = player.position.x;
        }

        tryPos.z += sub.z;
        if (!acceptAxis(tryPos)) {
            if (s_diagnosticsEnabled)
                logRejectedMove("Z", player.position, sub,
                                firstOverlappingSolid(playerAabbAt(tryPos), boxes));
            tryPos.z = player.position.z;
        }

        player.position = tryPos;
        player.position.x = std::clamp(player.position.x, bounds.minX, bounds.maxX);
        player.position.z = std::clamp(player.position.z, bounds.minZ, bounds.maxZ);
    }
}

glm::vec3 resolveThirdPersonEye(const glm::vec3& focus,
                                const glm::vec3& desiredEye,
                                const std::vector<CollisionSolid>& boxes)
{
    glm::vec3 delta = desiredEye - focus;
    float fullLen = glm::length(delta);

    // Law focus == desired, ma-nerga3sh coincident lookAt — ne5tar direction default.
    glm::vec3 dir(0.0f, 0.0f, 1.0f);
    if (fullLen >= 1e-6f)
        dir = delta / fullLen;
    else
        fullLen = 0.0f;

    const bool focusInside = pointInsideAnySolid(focus, boxes);

    float nearestT = 1.0f;
    bool hit = false;
    if (fullLen >= 1e-6f) {
        for (const CollisionSolid& solid : boxes) {
            if (!solid.world.valid())
                continue;
            float tHit = 1.0f;
            if (segmentHitsAabb(focus, desiredEye, solid.world, tHit)) {
                if (tHit < nearestT) {
                    nearestT = tHit;
                    hit = true;
                }
            }
        }
    }

    if (!hit && !focusInside && fullLen >= 1e-6f) {
        if (isUsableCameraEye(desiredEye, focus, boxes))
            return desiredEye;
        return findValidatedFallbackEye(focus, dir, boxes);
    }

    // El camera lazm te2af abl el 7eeta, 7atta law el distance as8ar men el minimum.
    float safeMax = 0.0f;
    if (!focusInside && hit && fullLen >= 1e-6f)
        safeMax = nearestT * fullLen - s_camera.safetyMargin;
    if (safeMax < 0.0f)
        safeMax = 0.0f;
    if (fullLen >= 1e-6f)
        safeMax = std::min(safeMax, fullLen);

    // Normal boom: use collision-safe length (never inflate with minDistance).
    if (safeMax >= 1e-4f) {
        const glm::vec3 boomEye = focus + dir * safeMax;
        if (isUsableCameraEye(boomEye, focus, boxes))
            return boomEye;
        // SafeMax landed inside another solid — try slightly shorter samples.
        for (float scale : {0.75f, 0.5f, 0.25f}) {
            const glm::vec3 shorter = focus + dir * (safeMax * scale);
            if (isUsableCameraEye(shorter, focus, boxes))
                return shorter;
        }
    }

    // Zero-space / trapped: NEVER focus+0.001*dir without checking (kan gowa el 7eeta).
    return findValidatedFallbackEye(focus, dir, boxes);
}

glm::vec3 resolveInteractionEye(const glm::vec3& eye,
                                const std::vector<CollisionSolid>& boxes)
{
    // El interaction camera leha makan mo7adad, mesh lazm ne3amelha zay el third person.
    return pushOutOfAllSolids(eye, boxes, 0.08f);
}

bool isSpawnClear(const glm::vec3& spawn, const std::vector<CollisionSolid>& boxes)
{
    return !playerOverlapsSolids(playerAabbAt(spawn), boxes);
}

int countFurnitureSolids()
{
    int n = 0;
    for (const CollisionSolid& s : s_solids) {
        if (!s.architecture)
            ++n;
    }
    return n;
}

} // namespace Collision
