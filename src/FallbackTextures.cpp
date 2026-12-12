// ====================================================================================
//  FallbackTextures.cpp  —  [MODEL] magenta = missing texture, grey = default specular
// ====================================================================================
#include "FallbackTextures.h"

#include <glad/glad.h>

namespace {
    unsigned int s_specular = 0;
    unsigned int s_missingDiffuse = 0;

    unsigned int makeSolidRgba(unsigned char r, unsigned char g, unsigned char b, unsigned char a)
    {
        unsigned int id = 0;
        glGenTextures(1, &id);
        glBindTexture(GL_TEXTURE_2D, id);
        unsigned char px[] = { r, g, b, a };
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glBindTexture(GL_TEXTURE_2D, 0);
        return id;
    }
}

namespace FallbackTextures {

void init()
{
    if (s_specular == 0)
        s_specular = makeSolidRgba(32, 32, 32, 255); // weak default specular
    if (s_missingDiffuse == 0)
        s_missingDiffuse = makeSolidRgba(255, 0, 255, 255); // magenta
}

void shutdown()
{
    if (s_specular) { glDeleteTextures(1, &s_specular); s_specular = 0; }
    if (s_missingDiffuse) { glDeleteTextures(1, &s_missingDiffuse); s_missingDiffuse = 0; }
}

unsigned int defaultSpecular()
{
    return s_specular;
}

unsigned int missingDiffuse()
{
    return s_missingDiffuse;
}

} // namespace FallbackTextures
