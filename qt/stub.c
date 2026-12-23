// neo9 の Qt のプログラムに入る、足りない関数
#include <stddef.h>
int __cxa_atexit(void (*)(void *), void *, void *);
__attribute__((weak)) int __cxa_thread_atexit(void (*f)(void *), void *p, void *d) { return __cxa_atexit(f, p, d); }   // スレッドは 1 つなので、終わりに片づける
void *mremap(void *p, size_t o, size_t n, int f, ...) { return (void *)-1; }
