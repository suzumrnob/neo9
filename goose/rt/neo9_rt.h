/* neo9 で動く Goose のプログラムのための、足りない部品 (すべての C の先頭で読まれる) */
#pragma once
#define _WASI_EMULATED_SIGNAL
#define _WASI_EMULATED_PROCESS_CLOCKS
#define _WASI_EMULATED_GETPID
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <signal.h>
#include <unistd.h>
#include <pthread.h>
#include <errno.h>
#include <time.h>
typedef struct { int si_code; void *si_addr; } n9_siginfo_t;
#define siginfo_t n9_siginfo_t
struct sigaction { union { void (*sa_handler)(int); void (*sa_sigaction)(int, siginfo_t *, void *); }; int sa_flags; int sa_mask; };
#define SA_SIGINFO 4
#define SA_ONSTACK 8
#define SA_NODEFER 16
static inline int sigaction(int s, const struct sigaction *a, struct sigaction *b) { return 0; }
static inline int n9_sigemptyset(void *s) { return 0; }
#define sigemptyset(s) n9_sigemptyset(s)
typedef struct { void *ss_sp; int ss_flags; size_t ss_size; } stack_t;
#define SS_DISABLE 2
#define SIGSTKSZ 8192
static inline int sigaltstack(const stack_t *a, stack_t *b) { if (b) b->ss_flags = 0; return 0; }
static inline int pause(void) { return usleep(100000); }
/* コアの数 */
__attribute__((import_module("os9"), import_name("F$Cores"))) int n9_cores(void);
static inline long n9_sysconf(int n) { return n == _SC_NPROCESSORS_ONLN ? n9_cores() : sysconf(n); }
#define sysconf n9_sysconf
#ifdef _REENTRANT
/* スレッドのスタックは 2 MB (大きさを決めずに作ると、標準ライブラリーの 128 KB になる) */
#define GS_THREAD_STACK ((size_t)2 << 20)
static inline int n9_pthread_create(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *p) {
    pthread_attr_t d;
    if (a) return pthread_create(t, a, f, p);
    pthread_attr_init(&d);
    pthread_attr_setstacksize(&d, GS_THREAD_STACK);
    int e = pthread_create(t, &d, f, p);
    pthread_attr_destroy(&d);
    return e;
}
#define pthread_create n9_pthread_create
#endif
#include <wasi/api.h>
/* 今いるディレクトリ */
__attribute__((import_module("os9"), import_name("F$ID"))) int n9_id(void);
__attribute__((import_module("os9"), import_name("F$GPrDsc"))) int n9_prdsc(int pid, void *buf);
static inline char *n9_getcwd(char *b, size_t n) {
    static struct { char head[188], cwd[256], rest[768]; } d;
    if (n9_prdsc(n9_id(), &d) < 0) return 0;
    size_t k = strlen(d.cwd);
    if (!b) b = (char *)malloc(n = k + 1);
    if (k + 1 > n) return 0;
    return (char *)memcpy(b, d.cwd, k + 1);
}
#define getcwd n9_getcwd
/* 自分の実行ファイルの場所 */
static inline ssize_t n9_readlink(const char *p, char *b, size_t n) {
    if (strcmp(p, "/proc/self/exe")) return readlink(p, b, n);
    __wasi_size_t c, z;
    if (__wasi_args_sizes_get(&c, &z) || !c) return -1;
    uint8_t **v = (uint8_t **)malloc(c * sizeof *v), *s = (uint8_t *)malloc(z);
    if (__wasi_args_get(v, s)) return -1;
    size_t k = 0;
    if (!strchr((char *)s, '/')) { memcpy(b, "/h0/CMDS/", 9); k = 9; }
    else if (*s != '/' && getcwd(b, n)) { k = strlen(b); b[k++] = '/'; if (s[0] == '.' && s[1] == '/') s += 2; }
    size_t l = strlen((char *)s);
    if (k + l > n) return -1;
    memcpy(b + k, s, l);
    return (ssize_t)(k + l);
}
#define readlink n9_readlink
#ifndef _REENTRANT
#define flockfile(f) ((void)0)
#define funlockfile(f) ((void)0)
#endif
