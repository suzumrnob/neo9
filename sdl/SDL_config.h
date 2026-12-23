/* neo9 用の SDL の設定 */
#ifndef SDL_config_h_
#define SDL_config_h_
#include "SDL_platform.h"
#define HAVE_STDARG_H 1
#define HAVE_STDDEF_H 1
#define HAVE_STDINT_H 1
#define HAVE_STDIO_H 1
#define SIZEOF_VOIDP 4
#ifndef NEO9_SDL                      /* 利用者のプログラムの側: 普通の見出しも読む */
#define STDC_HEADERS 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_STRINGS_H 1
#define HAVE_CTYPE_H 1
#define HAVE_MATH_H 1
#define HAVE_LIBC 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_INTTYPES_H 1
#endif
#define HAVE_GCC_ATOMICS 1
#define SDL_AUDIO_DRIVER_DUMMY 1      /* 中身は neo9_audio.c */
#define SDL_VIDEO_DRIVER_DUMMY 1      /* 中身は neo9_video.c */
#define SDL_VIDEO_OPENGL 1             /* SDL_GL_*: 中身はモジュール gl (OpenGL ES 3.0) */
#define SDL_VIDEO_OPENGL_ES2 1
#define SDL_VIDEO_RENDER_OGL_ES2 1     /* SDL_Renderer を GPU で描く */
#define SDL_JOYSTICK_VIRTUAL 1        /* ブラウザーのゲームパッドを、仮想のジョイスティックとしてつなぐ */
#define SDL_HAPTIC_DUMMY 1
#define SDL_HIDAPI_DISABLED 1
#define SDL_SENSOR_DUMMY 1
#define SDL_LOADSO_DLOPEN 1
#define SDL_THREAD_PTHREAD 1           /* 中身は neo9_thread.c */
#define SDL_TIMER_UNIX 1
#define SDL_FILESYSTEM_DUMMY 1
#define SDL_POWER_HARDWIRED 1
#endif
