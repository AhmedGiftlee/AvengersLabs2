#ifndef AVENGERS_COLLISION_H
#define AVENGERS_COLLISION_H

#include "Common.h"
#include "Scene.h"

#include <string>
#include <vector>
#include <glm/glm.hpp>

// Ahmed owns Collision.* — simple AABB player + third-person camera collision.
// University-style: no physics engine, just boxes and segment tests.

struct Aabb {
    glm::vec3 min{0.0f};
    glm::vec3 max{0.0f};

    bool valid() const { return min.x <= max.x && min.y <= max.y && min.z <= max.z; }
    glm::vec3 center() const { return 0.5f * (min + max); }
    glm::vec3 size() const { return max - min; }
};

struct CollisionSolid {
    Aabb world{};
    std::string objectId;
    bool architecture = false; // wall slab / room shell stand-in
};

namespace Collision {
    // Tunable player capsule-like box (feet at player.position.y).
    struct PlayerSettings {
        float radius = 0.28f;       // half-width / half-depth on XZ
        float height = 1.70f;       // vertical extent
        float maxStepDistance = 0.12f; // subdivide long moves (anti-tunnel)
        float skin = 0.02f;         // tiny gap so we do not stick in surfaces
    };

    struct CameraSettings {
        float safetyMargin = 0.18f; // keep camera this far in front of a hit
        float minDistance = 0.35f;  // preferred floor when space allows — NEVER forced past a hit
        float lookAtEpsilon = 0.05f; // tiny boom length so eye != look-at when fully collapsed
    };

    PlayerSettings& playerSettings();
    CameraSettings& cameraSettings();

    // Rebuild world solids from the active loaded scene (call after animations).
    // Room shells become four wall slabs + per-mesh furniture (never one room-filling AABB).
    void rebuildSolids(const LoadedScene& scene);

    const std::vector<CollisionSolid>& solids();

    // Development diagnostic: log when the rejected collider or axis changes.
    // Disabled by default; call setDiagnosticsEnabled(true) while investigating.
    void setDiagnosticsEnabled(bool enabled);

    // Test-only: replace the active solid list (C06 injects a blocker without rebuild).
    void replaceSolidsForTest(std::vector<CollisionSolid> boxes);

    // Helpers used by tests and gameplay.
    Aabb playerAabbAt(const glm::vec3& feetPosition);
    bool aabbOverlap(const Aabb& a, const Aabb& b);
    bool pointInsideAabb(const glm::vec3& p, const Aabb& box);
    bool playerOverlapsSolids(const Aabb& playerBox, const std::vector<CollisionSolid>& boxes);

    // Segment vs AABB (slab method). tHit in [0,1] along (to - from) if true.
    bool segmentHitsAabb(const glm::vec3& from, const glm::vec3& to,
                         const Aabb& box, float& tHit);

    // World AABB of one scene object (uses base + animation transform). Empty if no mesh.
    Aabb computeObjectWorldAabb(const LoadedScene& scene, const SceneObject& object);

    // Move on XZ with separate axis tests (wall sliding) + step subdivision.
    // If already overlapping (animated door), allow steps that reduce penetration only.
    void movePlayer(PlayerState& player, const glm::vec3& worldMoveDir, float deltaTime,
                    const SceneBounds& bounds,
                    const std::vector<CollisionSolid>& boxes);

    // Shorten third-person eye if architecture/furniture blocks the boom arm.
    // Collision-safe max distance always wins over preferred minDistance.
    glm::vec3 resolveThirdPersonEye(const glm::vec3& focus,
                                    const glm::vec3& desiredEye,
                                    const std::vector<CollisionSolid>& boxes);

    // Interaction override: keep authored eye unless it sits inside a solid (small push-out).
    glm::vec3 resolveInteractionEye(const glm::vec3& eye,
                                    const std::vector<CollisionSolid>& boxes);

    // True if feet spawn does not overlap solids (vertical band still applied).
    bool isSpawnClear(const glm::vec3& spawn,
                      const std::vector<CollisionSolid>& boxes);

    // Count non-architecture solids (furniture / props) — used by P08.
    int countFurnitureSolids();
}

#endif
