#include "UI.h"

namespace UI {

void init() {}
void shutdown() {}

void draw(const AppState& /*state*/, int /*framebufferWidth*/, int /*framebufferHeight*/)
{
    // Foundation stub: Ahmed implements four visible on-screen camera buttons.
}

void handleCameraHotkeys(AppState& state, int key, bool pressedEdge)
{
    if (!pressedEdge) return;
    // F1-F4 mapping documented in docs/CONTROLS.md — full wiring is Ahmed's task.
    (void)state;
    (void)key;
}

} // namespace UI
