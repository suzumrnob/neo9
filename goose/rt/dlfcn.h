/* neo9: 動的なライブラリーは使えない */
#pragma once
#define RTLD_NOW 1
#define RTLD_LOCAL 2
static inline void *dlopen(const char *a, int b) { return 0; }
static inline char *dlerror(void) { return (char *)"neo9 has no dynamic libraries"; }
static inline void *dlsym(void *a, const char *b) { return 0; }
