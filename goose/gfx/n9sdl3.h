/* 公式の gfx・audio が使う SDL3 の関数を、neo9 の上に作る。n9sdl3_gpu.c と n9sdl3_win.c で分け合うもの */
#pragma once
#include <SDL3/SDL.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "neo9.h"
struct SDL_Window { N9Win w; char title[512]; SDL_WindowFlags flags; bool gl; };
bool n9_err(const char *fmt, ...);
SDL_Window *n9_window(void);                      /* 開いている窓。なければ 0 */
void n9_pump(void);                               /* できごとと音 */
void n9_audio(void);
bool n9_glopen(SDL_Window *w);                    /* この窓を GPU で描く */
void n9_glclose(void);
void n9_glswap(int sync, int w, int h);
int n9_glsync(void);
