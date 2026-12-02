#include "Scene2.h"

namespace Scene2 {

bool load(LoadedScene& out)
{
    // Expected: out is SceneSystem::scene2().
    if (!SceneSystem::initScene2(out))
        return false;
    configureLighting(out);
    configureInteractions(out);
    return true;
}

void configureInteractions(LoadedScene& /*scene*/)
{
    // Mohamed configures Scene 2 interactive objects.
}

void configureLighting(LoadedScene& /*scene*/)
{
    // Mohamed fills SceneLighting with visible dir/point/spot values.
    // Foundation already sets a distinct point.diffuse baseline in initScene2.
}

} // namespace Scene2
