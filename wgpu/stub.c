// libwebgpu.a: プログラムの側に入る、表を通して呼ぶだけの関数。初めて呼んだときにモジュール wgpu をつなぐ
#include <webgpu/webgpu.h>
#define SYS(n) __attribute__((import_module("os9"),import_name(n)))
SYS("F$Link") int F_Link(const char*);SYS("F$Entry") int F_Entry(int,const char*);SYS("I$Write") int I_Write(int,const void*,int);SYS("F$Exit") void F_Exit(int);
#include "wgpu_funcs.h"
#define T_(r,n,a,c) r(*n)a;
typedef struct{WG_FUNCS(T_)}T;static const T*t;static __attribute__((noinline,cold)) void ld(void){int m=F_Link("wgpu");if(m<0){I_Write(2,"wgpu: module not found\n",23);F_Exit(0x100|221);}t=((const T*(*)(void))F_Entry(m,"api"))();}
#define W(r,n,a,c) r n a{if(__builtin_expect(!t,0))ld();return t->n c;}
WG_FUNCS(W)
