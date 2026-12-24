#include "Render3D/GL.h"

namespace gl
{
#define ROGUE_GL_DEFINE(ret, name, args) PFN_##name name = nullptr;
ROGUE_GL_FUNCTIONS(ROGUE_GL_DEFINE)
#undef ROGUE_GL_DEFINE

bool loadFunctions()
{
    bool ok = true;
#define ROGUE_GL_LOAD(ret, name, args) \
    name = reinterpret_cast<PFN_##name>(SDL_GL_GetProcAddress("gl" #name)); \
    if (name == nullptr) \
    { \
        SDL_Log("OpenGL function is missing: gl" #name); \
        ok = false; \
    }
    ROGUE_GL_FUNCTIONS(ROGUE_GL_LOAD)
#undef ROGUE_GL_LOAD
    return ok;
}
} // namespace gl
