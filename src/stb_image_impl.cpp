// STB image implementation lives in exactly one translation unit.
// model.h and other headers include stb_image.h without this define.
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
