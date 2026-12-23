/* neo9: 場所の予約は、メモリーを伸ばすことで代える */
#pragma once
#include <stddef.h>
#define PROT_NONE 0
#define PROT_READ 1
#define PROT_WRITE 2
#define MAP_SHARED 1
#define MAP_PRIVATE 2
#define MAP_FIXED 16
#define MAP_ANON 32
#define MAP_ANONYMOUS 32
#define MAP_FAILED ((void *)-1)
#define MADV_DONTNEED 4
static inline void *mmap(void *a, size_t n, int p, int f, int fd, long long o) { size_t r = __builtin_wasm_memory_grow(0, (n + 65535) >> 16); return r == (size_t)-1 ? MAP_FAILED : (void *)(r << 16); }
static inline int munmap(void *a, size_t n) { return 0; }
static inline int mprotect(void *a, size_t n, int p) { return 0; }
static inline int madvise(void *a, size_t n, int k) { return -1; } /* 返せない */
