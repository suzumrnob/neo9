// libGL.a / libGLESv2.a: プログラムの側に入る、表を通して呼ぶだけの関数。初めて呼んだときにモジュール gl をつなぐ
#include <GLES3/gl3.h>
#include "gl_auto.h"
#define SYS(n) __attribute__((import_module("os9"),import_name(n)))
SYS("F$Link") int F_Link(const char*);SYS("F$Entry") int F_Entry(int,const char*);SYS("I$Write") int I_Write(int,const void*,int);SYS("F$Exit") void F_Exit(int);
#define T_(r,n,a,c) r(*n)a;
typedef struct{GL_FUNCS(T_)}T;static const T*n9t;static __attribute__((noinline,cold)) void ld(void){int m=F_Link("gl");if(m<0){I_Write(2,"gl: module not found\n",21);F_Exit(0x100|221);}n9t=((const T*(*)(void))F_Entry(m,"api"))();}
#define W(r,n,a,c) r n a{if(__builtin_expect(!n9t,0))ld();return n9t->n c;}
GL_FUNCS(W)
