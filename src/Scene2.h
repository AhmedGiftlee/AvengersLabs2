// [SCENE2] Dr Room — see Scene2.cpp.
#ifndef AVENGERS_SCENE2_H
#define AVENGERS_SCENE2_H

#include "Scene.h"

// Mohamed owns Scene2.* — Operating Room layout + lighting config.
namespace Scene2 {
    bool load(LoadedScene& out);
    void configureInteractions(LoadedScene& scene);
    void configureLighting(LoadedScene& scene);
}

#endif
