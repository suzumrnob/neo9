/* libSDL2.a: プログラムの側に入る、表を通して呼ぶだけの関数。初めて呼んだときにモジュール SDL2 を F$Link でつなぐ */
#include "SDL.h"
#include "SDL_syswm.h"
#include "SDL_vulkan.h"
#include <stdarg.h>
#define SYS(n) __attribute__((import_module("os9"),import_name(n)))
SYS("F$Link") int F_Link(const char*);SYS("F$Entry") int F_Entry(int,const char*);SYS("I$Write") int I_Write(int,const void*,int);SYS("F$Exit") void F_Exit(int);
#define SDL_DYNAPI_PROC(rc,fn,params,args,ret) rc(SDLCALL*fn)params;
typedef struct{
#include "SDL_dynapi_procs.h"
}T;
#undef SDL_DYNAPI_PROC
#ifdef _REENTRANT
/* cc -pthread のとき (LIB/cc/mt/lib): 関数の表はスレッドごとなので、つなぐのもスレッドごと。スレッドを作る入口をモジュールに渡す */
#include <pthread.h>
#include <stdlib.h>
#define TLS _Thread_local
static void*go(void*);struct st{void(*f)(void*);void*p;};
static int mk(void(*f)(void*),void*p,unsigned z,unsigned*o){struct st*s=malloc(sizeof*s);if(!s)return-1;s->f=f;s->p=p;pthread_attr_t a;pthread_attr_init(&a);pthread_attr_setstacksize(&a,!z?1<<20:z<1<<18?1<<18:(z+15&~15u));pthread_t t;int e=pthread_create(&t,&a,go,s);pthread_attr_destroy(&a);if(e)free(s);*o=(unsigned)t;return e;}
static int tjoin(unsigned t){return pthread_join((pthread_t)t,0);}static int tdetach(unsigned t){return pthread_detach((pthread_t)t);}
static const struct{int(*c)(void(*)(void*),void*,unsigned,unsigned*);int(*j)(unsigned),(*d)(unsigned);}H={mk,tjoin,tdetach};
#define HOOK ((void(*)(const void*))F_Entry(m,"n9_threads"))(&H);
#else
#define TLS
#define HOOK
#endif
static TLS T*t;static __attribute__((noinline,cold)) void ld(void){int m=F_Link("SDL2");if(m<0){I_Write(2,"SDL2: module not found\n",23);F_Exit(0x100|221);}HOOK t=((T*(*)(void))F_Entry(m,"api"))();}
#define N if(__builtin_expect(!t,0))ld();
#ifdef _REENTRANT
static void*go(void*v){struct st s=*(struct st*)v;free(v);N s.f(s.p);return 0;}
#endif
#define SDL_DYNAPI_PROC_NO_VARARGS
#define SDL_DYNAPI_PROC(rc,fn,params,args,ret) rc SDLCALL fn params{N ret t->fn args;}
#include "n9procs.h"
#define FMT char b[4096];va_list ap;va_start(ap,fmt);N t->SDL_vsnprintf(b,sizeof b,fmt,ap);va_end(ap);
int SDL_SetError(const char*fmt,...){FMT return t->SDL_SetError("%s",b);}
int SDL_sscanf(const char*s,const char*fmt,...){va_list ap;va_start(ap,fmt);N int r=t->SDL_vsscanf(s,fmt,ap);va_end(ap);return r;}
int SDL_snprintf(char*s,size_t n,const char*fmt,...){va_list ap;va_start(ap,fmt);N int r=t->SDL_vsnprintf(s,n,fmt,ap);va_end(ap);return r;}
int SDL_asprintf(char**s,const char*fmt,...){va_list ap;va_start(ap,fmt);N int r=t->SDL_vasprintf(s,fmt,ap);va_end(ap);return r;}
void SDL_Log(const char*fmt,...){FMT t->SDL_Log("%s",b);}
void SDL_LogMessage(int c,SDL_LogPriority p,const char*fmt,...){FMT t->SDL_LogMessage(c,p,"%s",b);}
#define L(n) void SDL_Log##n(int c,const char*fmt,...){FMT t->SDL_Log##n(c,"%s",b);}
L(Verbose)L(Debug)L(Info)L(Warn)L(Error)L(Critical)
/* FILE はプログラムの側の標準ライブラリーのものなので、こちらで包む */
#define FP ((FILE*)c->hidden.unknown.data1)
static Sint64 SDLCALL fsz(SDL_RWops*c){long p=ftell(FP);fseek(FP,0,SEEK_END);long n=ftell(FP);fseek(FP,p,SEEK_SET);return n;}
static Sint64 SDLCALL fsk(SDL_RWops*c,Sint64 o,int w){return fseek(FP,(long)o,w)?SDL_SetError("seek failed"):ftell(FP);}
static size_t SDLCALL frd(SDL_RWops*c,void*p,size_t z,size_t n){size_t r=fread(p,z,n,FP);if(!r&&ferror(FP))SDL_Error(SDL_EFREAD);return r;}
static size_t SDLCALL fwr(SDL_RWops*c,const void*p,size_t z,size_t n){size_t r=fwrite(p,z,n,FP);if(!r&&ferror(FP))SDL_Error(SDL_EFWRITE);return r;}
static int SDLCALL fcl(SDL_RWops*c){int r=0;if(c->hidden.unknown.data2&&fclose(FP))r=SDL_Error(SDL_EFWRITE);SDL_FreeRW(c);return r;}
SDL_RWops*SDL_RWFromFP(FILE*f,SDL_bool a){SDL_RWops*c=SDL_AllocRW();if(c){c->size=fsz;c->seek=fsk;c->read=frd;c->write=fwr;c->close=fcl;c->hidden.unknown.data1=f;c->hidden.unknown.data2=(void*)(size_t)a;c->type=SDL_RWOPS_STDFILE;}return c;}
