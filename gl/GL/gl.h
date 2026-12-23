/* デスクトップの OpenGL 用に書かれたプログラムのための見出し。中身は OpenGL ES 3.0 (WebGL2) で、OpenGL 3.3 の核の部分とほぼ同じ */
#ifndef N9_GL_GL_H
#define N9_GL_GL_H
#include <GLES3/gl3.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef double GLdouble;typedef double GLclampd;typedef float GLclampf;
#define GL_BGRA 0x80E1
#define GL_BGR 0x80E0
#define GL_FILL 0x1B02
#define GL_LINE 0x1B01
#define GL_POINT 0x1B00
#define GL_MULTISAMPLE 0x809D
#define GL_FRAMEBUFFER_SRGB 0x8DB9
#define GL_PROGRAM_POINT_SIZE 0x8642
#define GL_LINE_SMOOTH 0x0B20
#define GL_TEXTURE_CUBE_MAP_SEAMLESS 0x884F
#define GL_CLAMP_TO_BORDER 0x812D
#define GL_TEXTURE_BORDER_COLOR 0x1004
#define GL_CONTEXT_PROFILE_MASK 0x9126
#define GL_WRITE_ONLY 0x88B9
#define GL_READ_ONLY 0x88B8
#define GL_READ_WRITE 0x88BA
#define GL_TEXTURE_MAX_ANISOTROPY 0x84FE
#define GL_FRONT_LEFT 0x0400
#define GL_BACK_LEFT 0x0402
void glClearDepth(double);void glDepthRange(double,double);void glPolygonMode(GLenum,GLenum);void glDrawBuffer(GLenum);void glPointSize(float);void*glMapBuffer(GLenum,GLenum);
#ifdef __cplusplus
}
#endif
#endif
