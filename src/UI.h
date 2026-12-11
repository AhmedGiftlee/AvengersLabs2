#ifndef AVENGERS_UI_H
#define AVENGERS_UI_H

#include "Common.h"
#include "CameraController.h"

struct GLFWwindow;

// Shared with draw + mouse + layout tests (framebuffer pixel space, origin bottom-left).
struct UiButtonRect {
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;
    CameraButtonId id = CameraButtonId::Top;
    const char* label = "";
};

// Ahmed owns UI.* — Batch 2 / 2.1: four visible camera buttons + overlay.
namespace UI {
    // Returns false if UI shaders failed to link (resources still cleaned in shutdown).
    bool init();
    void shutdown();

    bool isReady(); // true after successful init

    // Draw after the 3D scene. Saves/restores GL state touched by the overlay.
    void draw(const AppState& state, int framebufferWidth, int framebufferHeight);

    void handleCameraHotkeys(AppState& state, int key, bool pressedEdge);

    void processMouse(GLFWwindow* window, AppState& state,
                      int framebufferWidth, int framebufferHeight);

    // Pure layout helper — same math as draw/mouse. Safe for fbW/fbH <= 0 (returns empty).
    void computeCameraButtonLayout(int framebufferWidth, int framebufferHeight,
                                   UiButtonRect out[4]);

    // True if all four buttons lie fully inside [0,fbW] x [0,fbH].
    bool layoutFitsFramebuffer(int framebufferWidth, int framebufferHeight);

    // 5x7 pixel rows of one font character (bit 4 = left pixel). Used by Yousef's
    // monitor screen so it can write text with the same font. False if not in the font.
    bool glyphRows(char c, unsigned char rows[7]);
}

#endif
