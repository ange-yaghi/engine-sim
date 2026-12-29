#ifndef ATG_ENGINE_SIM_MACOS_OPENGL_H
#define ATG_ENGINE_SIM_MACOS_OPENGL_H

// Replaces delta-studio's OpenGL.h, which pulls in Windows.h and WGL. The
// framework exports every core profile entry point so no loader is needed.

#ifndef GL_SILENCE_DEPRECATION
#define GL_SILENCE_DEPRECATION
#endif

#include <OpenGL/gl3.h>

#endif /* ATG_ENGINE_SIM_MACOS_OPENGL_H */
