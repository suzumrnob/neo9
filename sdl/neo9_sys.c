/* neo9 用の SDL の時計、タイマー、ファイル、モジュールの読み込み、メモリー */
#include "../SDL_internal.h"
#include "SDL_timer.h"
#include "SDL_filesystem.h"
#include "SDL_loadso.h"
#include "SDL_thread.h"
#include "../thread/SDL_systhread.h"
#include "neo9.h"
#include <stdio.h>
/* ----- 時計 ----- */
static double t0;void SDL_TicksInit(void){if(!t0)t0=F_Tick();}void SDL_TicksQuit(void){t0=0;}
Uint64 SDL_GetTicks64(void){if(!t0)SDL_TicksInit();return(Uint64)(F_Tick()-t0);}Uint32 SDL_GetTicks(void){return(Uint32)SDL_GetTicks64();}
Uint64 SDL_GetPerformanceCounter(void){return(Uint64)(F_Tick()*1e6);}Uint64 SDL_GetPerformanceFrequency(void){return 1000000000ull;}
void SDL_Delay(Uint32 ms){double e=F_Tick()+ms;for(;;){NEO9_AudioPump();NEO9_TimerPump();double l=e-F_Tick();if(l<=0){F_ID();return;}F_Sleep(l>10?10:l);}}
/* ----- タイマー ----- cc -pthread で作ったプログラムでは、専用のスレッド (TT) が呼ぶ。そうでなければ、できごとの受け取りや待ちのときに呼ぶ */
typedef struct T{int id;Uint32 iv;double at;SDL_TimerCallback f;void*p;struct T*next;}T;static T*timers;static int nid,inside,tquit;static SDL_mutex*TM;static SDL_cond*TC;static SDL_Thread*TT;static SDL_SpinLock TL;
static double timers_run(void);static int SDLCALL timerthread(void*u){SDL_LockMutex(TM);while(!tquit){double w=timers_run()-F_Tick();if(tquit)break;if(w>0)SDL_CondWaitTimeout(TC,TM,w>1e6?1000000:(Uint32)(w+.999));}SDL_UnlockMutex(TM);return 0;}
int SDL_TimerInit(void){SDL_AtomicLock(&TL);if(!TM)TM=SDL_CreateMutex();if(NEO9_Threaded()&&!TT){if(!TC)TC=SDL_CreateCond();tquit=0;TT=SDL_CreateThreadInternal(timerthread,"SDLTimer",0,0);}SDL_AtomicUnlock(&TL);return 0;}
void SDL_TimerQuit(void){if(TT){SDL_LockMutex(TM);tquit=1;SDL_CondSignal(TC);SDL_UnlockMutex(TM);SDL_WaitThread(TT,0);TT=0;}while(timers){T*t=timers;timers=t->next;SDL_free(t);}}
SDL_TimerID SDL_AddTimer(Uint32 iv,SDL_TimerCallback f,void*p){T*t=SDL_calloc(1,sizeof*t);if(!t){SDL_OutOfMemory();return 0;}if(!TM||NEO9_Threaded()&&!TT)SDL_TimerInit();t->iv=iv;t->at=F_Tick()+iv;t->f=f;t->p=p;SDL_LockMutex(TM);int id=t->id=++nid;t->next=timers;timers=t;if(TT)SDL_CondSignal(TC);SDL_UnlockMutex(TM);return id;}
SDL_bool SDL_RemoveTimer(SDL_TimerID id){SDL_bool r=SDL_FALSE;SDL_LockMutex(TM);for(T**q=&timers;*q;q=&(*q)->next)if((*q)->id==id){T*t=*q;*q=t->next;SDL_free(t);r=SDL_TRUE;break;}SDL_UnlockMutex(TM);return r;}
/* 鍵を取って呼ぶ。コールバックの間は鍵を放す。次に呼ぶべき時刻を返す */
void NEO9_TimerPump(void){if(TT||inside||!timers)return;inside=1;SDL_LockMutex(TM);timers_run();SDL_UnlockMutex(TM);inside=0;}
static double timers_run(void){double n=F_Tick(),nx=1e300;for(int g=0;g<64;g++){T*t;for(t=timers;t&&t->at>n;t=t->next);if(!t)break;int id=t->id;Uint32 iv=t->iv;SDL_TimerCallback f=t->f;void*p=t->p;SDL_UnlockMutex(TM);Uint32 r=f(iv,p);SDL_LockMutex(TM);for(t=timers;t&&t->id!=id;t=t->next);if(!t)continue;if(!r)SDL_RemoveTimer(id);else{t->iv=r;t->at+=r;if(t->at<n-200)t->at=n+r;}}for(T*t=timers;t;t=t->next)if(t->at<nx)nx=t->at;return nx;}
/* ----- ファイル ----- */
struct N9FILE{int fd,err,rn,ri;double pos;unsigned char b[4096];};static struct N9FILE E={2};FILE*const n9_stderr=&E;
FILE*fopen(const char*n,const char*m){char nb[600];if(!SDL_strncmp(n,"/tmp/",5)){SDL_snprintf(nb,sizeof nb,"/h0/TMP/%s",n+5);n=nb;}int up=SDL_strchr(m,'+')!=0,fd;if(*m=='r')fd=I_Open(n,up?3:1);else if(*m=='w')fd=I_Create(n,up?3:2,0x100|0x0b);else{fd=I_Open(n,up?3:2);if(fd<0)fd=I_Create(n,up?3:2,0x0b);else I_Seek(fd,0,2);}if(fd<0)return 0;FILE*f=SDL_calloc(1,sizeof*f);if(!f){I_Close(fd);return 0;}f->fd=fd;return f;}
int fclose(FILE*f){int r=I_Close(f->fd);if(f!=&E)SDL_free(f);return r<0?EOF:0;}
static void sync(FILE*f){if(f->rn>f->ri)I_Seek(f->fd,f->ri-f->rn,1);f->rn=f->ri=0;}
size_t fread(void*p,size_t z,size_t k,FILE*f){size_t n=z*k,t=0;if(!n)return 0;while(t<n){if(f->ri<f->rn){size_t m=f->rn-f->ri;if(m>n-t)m=n-t;SDL_memcpy((char*)p+t,f->b+f->ri,m);f->ri+=m;t+=m;continue;}f->rn=f->ri=0;int r;if(n-t>=sizeof f->b){r=I_Read(f->fd,(char*)p+t,n-t);if(r>0)t+=r;}else{r=I_Read(f->fd,f->b,sizeof f->b);if(r>0)f->rn=r;}if(r<=0){if(r<0&&r!=-211)f->err=1;break;}}return t/z;}
size_t fwrite(const void*p,size_t z,size_t k,FILE*f){sync(f);int r=I_Write(f->fd,p,z*k);if(r<0){f->err=1;return 0;}return r/z;}
int fseek(FILE*f,long o,int w){sync(f);return I_Seek(f->fd,o,w)<0?-1:0;}long ftell(FILE*f){double p=I_Seek(f->fd,0,1);return p<0?-1:(long)p-(f->rn-f->ri);}int ferror(FILE*f){return f->err;}int fflush(FILE*f){return 0;}
int fprintf(FILE*f,const char*m,...){char b[2000];va_list a;va_start(a,m);int n=SDL_vsnprintf(b,sizeof b,m,a);va_end(a);if(n>(int)sizeof b-1)n=sizeof b-1;I_Write(f->fd,b,n);return n;}char*fgets(char*b,int n,FILE*f){return 0;}
char*SDL_GetBasePath(void){return SDL_strdup("./");}
char*SDL_GetPrefPath(const char*org,const char*app){char b[500];if(!app){SDL_InvalidParamError("app");return 0;}I_MakDir("/h0/USER/PREF");SDL_snprintf(b,sizeof b,"/h0/USER/PREF/%s",app);I_MakDir(b);SDL_strlcat(b,"/",sizeof b);return SDL_strdup(b);}
/* ----- モジュール ----- SDL_LoadObject は F$Link そのもの */
void*SDL_LoadObject(const char*n){int m=F_Link(n);if(m<0){SDL_SetError("cannot link %s: ERROR #%d",n,-m);return 0;}return(void*)(m+1);}
void*SDL_LoadFunction(void*h,const char*n){int e=F_Entry((int)h-1,n);if(e<0){SDL_SetError("no function %s",n);return 0;}return(void*)e;}void SDL_UnloadObject(void*h){if(h)F_UnLink((int)h-1);}
/* ----- メモリー ----- SDL の malloc の元。後ろに伸ばすだけ */
void*n9_sbrk(long n){static char*top,*end;if(n<0)return(void*)-1;if(!n){if(!top)return(char*)(__builtin_wasm_memory_size(0)<<16);return top;}if(top+n>end){unsigned long pg=(n+0x3ffff)>>16;long a=__builtin_wasm_memory_grow(0,pg);if(a<0)return(void*)-1;char*s=(char*)(a<<16);if(s!=end)top=s;end=s+(pg<<16);}char*r=top;top+=n;return r;}
void abort(void){I_Write(2,"SDL: abort\n",11);F_Exit(228);__builtin_trap();}
void exit(int c){F_Exit(c);__builtin_trap();}void _exit(int c){exit(c);}
char*getenv(const char*n){return 0;}
int n9_errno;
int fiprintf(FILE*f,const char*m,...){char b[2000];va_list a;va_start(a,m);int n=SDL_vsnprintf(b,sizeof b,m,a);va_end(a);if(n>(int)sizeof b-1)n=sizeof b-1;I_Write(f->fd,b,n);return n;}
/* 64 ビットどうしの掛け算で 128 ビットを作る (コンパイラーが呼ぶ) */
typedef struct{unsigned long long lo,hi;}U2;void __multi3(U2*r,unsigned long long a,unsigned long long ah,unsigned long long b,unsigned long long bh){unsigned long long m=0xffffffffull,p=(a&m)*(b&m),q=(a>>32)*(b&m),s=(a&m)*(b>>32),t=(p>>32)+(q&m)+(s&m);r->lo=(p&m)|t<<32;r->hi=(a>>32)*(b>>32)+(q>>32)+(s>>32)+(t>>32)+a*bh+ah*b;}
char*strerror(int e){return"I/O error";}
