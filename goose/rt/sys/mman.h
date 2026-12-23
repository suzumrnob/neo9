/* neo9: 場所の予約は malloc の仲間に頼む。自分で memory.grow を呼ぶと、別のスレッドの malloc が伸ばしている最中に割り込み、同じ場所が二重に使われてしまう。触るまでは、本物のメモリーは減らない */
#pragma once
#include <stddef.h>
#include <stdlib.h>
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
static inline void *mmap(void *a, size_t n, int p, int f, int fd, long long o) { void *r = aligned_alloc(65536, (n + 65535) & ~(size_t)65535); return r ? r : MAP_FAILED; }
static inline int munmap(void *a, size_t n) { free(a); return 0; }
static inline int mprotect(void *a, size_t n, int p) { return 0; }
static inline int madvise(void *a, size_t n, int k) { return -1; } /* 返せない */
