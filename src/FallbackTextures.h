#ifndef AVENGERS_FALLBACK_TEXTURES_H
#define AVENGERS_FALLBACK_TEXTURES_H

// Shared 1x1 fallback textures created once after the GL context exists.
// Missing specular maps must bind defaultSpecular() — never leftover unit state.
// Magenta diffuse fallback is for failed loads only and does NOT satisfy "textured".
namespace FallbackTextures {
    void init(); // call once after gladLoadGL
    void shutdown();

    unsigned int defaultSpecular(); // dark grey 1x1 — deterministic weak specular
    unsigned int missingDiffuse();  // magenta 1x1 — makes missing diffuse obvious
}

#endif
