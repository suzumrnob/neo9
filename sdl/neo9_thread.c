/* neo9 用の SDL のスレッド、鍵、条件変数、セマフォ。
   スレッドを作るのはプログラムの側の pthread (stub.c)。cc -pthread で作ったプログラムだけが、その入口 H を渡してくる。
   H がないときはスレッドが 1 本なので、待ちの間に音とタイマーのコールバックを呼ぶ (それが起こしてくれることもある) */
#include "../../SDL_internal.h"
#include "SDL_thread.h"
#include "../SDL_thread_c.h"
#include "../SDL_systhread.h"
#include "neo9.h"
SYS("F$Tid") int F_Tid(void);
typedef struct{int(*create)(void(*)(void*),void*,unsigned,unsigned*);int(*join)(unsigned);int(*detach)(unsigned);}Hooks;
static const Hooks*H;
__attribute__((export_name("n9_threads"))) void n9_threads(const Hooks*h){H=h;}
int NEO9_Threaded(void){return H!=0;}
/* *p が v の間、until (ミリ秒) まで眠る。ときどき起きて、シグナルを受け取る */
static void nap(int*p,int v,double until){double l=until-F_Tick(),m=H?100:10;if(!H){NEO9_AudioPump();NEO9_TimerPump();if(__atomic_load_n(p,__ATOMIC_SEQ_CST)!=v)return;}if(l>0)__builtin_wasm_memory_atomic_wait32(p,v,(long long)((l<m?l:m)*1e6));F_ID();}
static double limit(Uint32 ms){return ms==SDL_MUTEX_MAXWAIT?1e300:F_Tick()+ms;}
/* ----- スレッド ----- */
static void run(void*p){SDL_RunThread((SDL_Thread*)p);}
int SDL_SYS_CreateThread(SDL_Thread*t){if(!H)return SDL_SetError("no threads: build the program with cc -pthread");unsigned h;if(H->create(run,t,t->stacksize,&h))return SDL_SetError("Not enough resources to create thread");t->handle=(SYS_ThreadHandle)h;return 0;}
void SDL_SYS_SetupThread(const char*n){}
SDL_threadID SDL_ThreadID(void){return(SDL_threadID)F_Tid();}
int SDL_SYS_SetThreadPriority(SDL_ThreadPriority p){return 0;}
void SDL_SYS_WaitThread(SDL_Thread*t){if(H)H->join((unsigned)t->handle);}
void SDL_SYS_DetachThread(SDL_Thread*t){if(H)H->detach((unsigned)t->handle);}
/* スレッドごとの場所。番号は 64 より小さい */
static SDL_TLSData*tls[64];
void SDL_SYS_InitTLSData(void){}void SDL_SYS_QuitTLSData(void){}
SDL_TLSData*SDL_SYS_GetTLSData(void){return tls[F_Tid()&63];}int SDL_SYS_SetTLSData(SDL_TLSData*d){tls[F_Tid()&63]=d;return 0;}
/* ----- 鍵 ----- 同じスレッドは重ねて取れる。s: 0 空き 1 使用中 2 待っている人がいる */
struct SDL_mutex{int s,owner,n;};
SDL_mutex*SDL_CreateMutex(void){SDL_mutex*m=SDL_calloc(1,sizeof*m);if(!m)SDL_OutOfMemory();return m;}
void SDL_DestroyMutex(SDL_mutex*m){SDL_free(m);}
int SDL_LockMutex(SDL_mutex*m){if(!m)return 0;int me=F_Tid(),c;if(__atomic_load_n(&m->owner,__ATOMIC_RELAXED)==me){m->n++;return 0;}
    c=__sync_val_compare_and_swap(&m->s,0,1);if(c)do{if(c==2||__sync_val_compare_and_swap(&m->s,1,2)!=0)nap(&m->s,2,1e300);}while((c=__sync_val_compare_and_swap(&m->s,0,2))!=0);
    __atomic_store_n(&m->owner,me,__ATOMIC_RELAXED);m->n=0;return 0;}
int SDL_TryLockMutex(SDL_mutex*m){if(!m)return 0;int me=F_Tid();if(__atomic_load_n(&m->owner,__ATOMIC_RELAXED)==me){m->n++;return 0;}if(__sync_val_compare_and_swap(&m->s,0,1))return SDL_MUTEX_TIMEDOUT;__atomic_store_n(&m->owner,me,__ATOMIC_RELAXED);m->n=0;return 0;}
int SDL_UnlockMutex(SDL_mutex*m){if(!m)return 0;if(__atomic_load_n(&m->owner,__ATOMIC_RELAXED)!=F_Tid())return SDL_SetError("mutex not owned by this thread");if(m->n){m->n--;return 0;}
    __atomic_store_n(&m->owner,0,__ATOMIC_RELAXED);if(__atomic_exchange_n(&m->s,0,__ATOMIC_SEQ_CST)==2)__builtin_wasm_memory_atomic_notify(&m->s,1);return 0;}
/* ----- 条件変数 ----- 知らせのたびに q が進む */
struct SDL_cond{int q;};
SDL_cond*SDL_CreateCond(void){SDL_cond*c=SDL_calloc(1,sizeof*c);if(!c)SDL_OutOfMemory();return c;}
void SDL_DestroyCond(SDL_cond*c){SDL_free(c);}
static int wake(SDL_cond*c,unsigned n){if(!c)return SDL_InvalidParamError("cond");__atomic_fetch_add(&c->q,1,__ATOMIC_SEQ_CST);__builtin_wasm_memory_atomic_notify(&c->q,n);return 0;}
int SDL_CondSignal(SDL_cond*c){return wake(c,1);}int SDL_CondBroadcast(SDL_cond*c){return wake(c,~0u);}
int SDL_CondWaitTimeout(SDL_cond*c,SDL_mutex*m,Uint32 ms){if(!c)return SDL_InvalidParamError("cond");int q=__atomic_load_n(&c->q,__ATOMIC_SEQ_CST),r=0;double e=limit(ms);SDL_UnlockMutex(m);
    while(__atomic_load_n(&c->q,__ATOMIC_SEQ_CST)==q){if(F_Tick()>=e){r=SDL_MUTEX_TIMEDOUT;break;}nap(&c->q,q,e);}SDL_LockMutex(m);return r;}
int SDL_CondWait(SDL_cond*c,SDL_mutex*m){return SDL_CondWaitTimeout(c,m,SDL_MUTEX_MAXWAIT);}
/* ----- セマフォ ----- */
struct SDL_semaphore{int n;};
SDL_sem*SDL_CreateSemaphore(Uint32 n){SDL_sem*s=SDL_calloc(1,sizeof*s);if(!s)SDL_OutOfMemory();else s->n=(int)n;return s;}
void SDL_DestroySemaphore(SDL_sem*s){SDL_free(s);}
int SDL_SemTryWait(SDL_sem*s){if(!s)return SDL_InvalidParamError("sem");int v=__atomic_load_n(&s->n,__ATOMIC_SEQ_CST);while(v>0)if(__atomic_compare_exchange_n(&s->n,&v,v-1,0,__ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST))return 0;return SDL_MUTEX_TIMEDOUT;}
int SDL_SemWaitTimeout(SDL_sem*s,Uint32 ms){int r=SDL_SemTryWait(s);if(r!=SDL_MUTEX_TIMEDOUT||!ms)return r;double e=limit(ms);while((r=SDL_SemTryWait(s))==SDL_MUTEX_TIMEDOUT&&F_Tick()<e)nap(&s->n,0,e);return r;}
int SDL_SemWait(SDL_sem*s){return SDL_SemWaitTimeout(s,SDL_MUTEX_MAXWAIT);}
Uint32 SDL_SemValue(SDL_sem*s){return s?__atomic_load_n(&s->n,__ATOMIC_SEQ_CST):0;}
int SDL_SemPost(SDL_sem*s){if(!s)return SDL_InvalidParamError("sem");__atomic_fetch_add(&s->n,1,__ATOMIC_SEQ_CST);__builtin_wasm_memory_atomic_notify(&s->n,1);return 0;}
