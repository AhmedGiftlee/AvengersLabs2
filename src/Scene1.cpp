#include "Scene1.h"

namespace Scene1 {

bool load(LoadedScene& out)
{
    // Expected: out is SceneSystem::scene1().
    if (!SceneSystem::initScene1(out))
        return false;
    configureInteractions(out);
    return true;
}

void configureInteractions(LoadedScene& /*scene*/)
{
    // Mostafa configures Scene 1's four interactive objects:
    // wheelchair, hospital door, table lamp, telephone (see docs/ASSET_REGISTRY.md).
}

} // namespace Scene1
