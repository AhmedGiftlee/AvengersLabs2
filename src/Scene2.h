#ifndef AVENGERS_SCENE2_H  
#define AVENGERS_SCENE2_H  // Remember that this header has already been included.

#include "Scene.h"  // Use the shared loaded-room type and access functions.


namespace Scene2 {  // Group the following operations under the Scene2 name.
    bool load(LoadedScene& out);  // Load the room, props, settings and detective into the caller's scene.
    void configureInteractions(LoadedScene& scene);  // Set up the four objects used by the shared E-key behaviour.
    void configureLighting(LoadedScene& scene);  // sets Scene 2’s light settings after its room objects have been loaded, so the code can use their actual positions.
}

#endif 
