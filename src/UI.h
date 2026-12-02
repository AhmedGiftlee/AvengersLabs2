#ifndef AVENGERS_UI_H
#define AVENGERS_UI_H

#include "Common.h"

// Ahmed owns UI.* — proposed interface.
// Four visible camera controls: Top, Front, Side, Perspective.
namespace UI {
    void init();
    void shutdown();

    // Draw a simple modern-OpenGL 2D overlay. Must restore GL state afterwards.
    void draw(const AppState& state, int framebufferWidth, int framebufferHeight);

    // Keyboard activation is sufficient for grading; mouse hit-testing optional later.
    void handleCameraHotkeys(AppState& state, int key, bool pressedEdge);
}

#endif
