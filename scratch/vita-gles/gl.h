/* OpenGL ES 2.0, as the Vita (vitaGL) and the Mac (OpenGL 4.1 core, which compiles GLSL ES
 * 1.00 through ARB_ES2_compatibility) both have it. Nothing here may use a call ES 2.0
 * lacks, except where marked. */
#ifndef GXR_GL_H
#define GXR_GL_H
#ifdef __vita__
#include <vitaGL.h>
#else
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl3.h>
#endif
#ifndef GL_COMPRESSED_RGBA_S3TC_DXT1_EXT
#define GL_COMPRESSED_RGBA_S3TC_DXT1_EXT 0x83F1
#endif
#endif
