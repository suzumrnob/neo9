// cc -pthread のとき、標準ライブラリーに足りないもの。C11 の <threads.h> と、コアの数
#include <pthread.h>
#include <threads.h>
#include <errno.h>
#include <stdlib.h>
#include <sched.h>
#include <unistd.h>
#define R(e) ((e)?thrd_error:thrd_success)
#define T(e) ({int e_=(e);e_==ETIMEDOUT?thrd_timedout:R(e_);})
#define M(m) ((pthread_mutex_t*)(m))
#define C(c) ((pthread_cond_t*)(c))
_Static_assert(sizeof(mtx_t)==sizeof(pthread_mutex_t)&&sizeof(cnd_t)==sizeof(pthread_cond_t)&&sizeof(tss_t)==sizeof(pthread_key_t),"C11");
// 最初のスレッドを作る前に、メモリーをまとめて伸ばしておく。あとから 1 つのスレッドが伸ばすと、ほかのスレッドで memcpy などのまとめて写す命令が、伸びる前の大きさで検査されて「範囲の外」と止まることがある (V8)。触るまでは、本物のメモリーは減らない
int __real_pthread_create(pthread_t*restrict,const pthread_attr_t*restrict,void*(*)(void*),void*restrict);
int __wrap_pthread_create(pthread_t*restrict t,const pthread_attr_t*restrict a,void*(*f)(void*),void*restrict p){static _Atomic int done;if(!done&&!__c11_atomic_exchange(&done,1,__ATOMIC_SEQ_CST))for(size_t n=256u<<20;n>=1u<<20;n/=2){void*q=malloc(n);__asm__ volatile("":"+r"(q));/* 消されないように */if(q){free(q);break;}}return __real_pthread_create(t,a,f,p);}
struct st{thrd_start_t f;void*a;};
static void*go(void*p){struct st s=*(struct st*)p;free(p);return(void*)s.f(s.a);}
int thrd_create(thrd_t*t,thrd_start_t f,void*a){struct st*s=malloc(sizeof*s);if(!s)return thrd_nomem;s->f=f;s->a=a;int e=pthread_create(t,0,go,s);if(e)free(s);return R(e);}
// thrd_exit と pthread_exit は、途中から抜けるしくみが WebAssembly 版の標準ライブラリーにないので作れない。関数から return すれば終わる
int thrd_join(thrd_t t,int*r){void*v;int e=pthread_join(t,&v);if(!e&&r)*r=(int)v;return R(e);}
void thrd_yield(void){sched_yield();}
void call_once(once_flag*o,void(*f)(void)){pthread_once((pthread_once_t*)o,f);}
int mtx_init(mtx_t*m,int k){pthread_mutexattr_t a;pthread_mutexattr_init(&a);if(k&mtx_recursive)pthread_mutexattr_settype(&a,PTHREAD_MUTEX_RECURSIVE);return R(pthread_mutex_init(M(m),&a));}
void mtx_destroy(mtx_t*m){pthread_mutex_destroy(M(m));}
int mtx_lock(mtx_t*m){return R(pthread_mutex_lock(M(m)));}
int mtx_unlock(mtx_t*m){return R(pthread_mutex_unlock(M(m)));}
int mtx_trylock(mtx_t*m){int e=pthread_mutex_trylock(M(m));return e==EBUSY?thrd_busy:R(e);}
int mtx_timedlock(mtx_t*restrict m,const struct timespec*restrict t){return T(pthread_mutex_timedlock(M(m),t));}
int cnd_init(cnd_t*c){return R(pthread_cond_init(C(c),0));}
void cnd_destroy(cnd_t*c){pthread_cond_destroy(C(c));}
int cnd_signal(cnd_t*c){return R(pthread_cond_signal(C(c)));}
int cnd_broadcast(cnd_t*c){return R(pthread_cond_broadcast(C(c)));}
int cnd_wait(cnd_t*c,mtx_t*m){return R(pthread_cond_wait(C(c),M(m)));}
int cnd_timedwait(cnd_t*restrict c,mtx_t*restrict m,const struct timespec*restrict t){return T(pthread_cond_timedwait(C(c),M(m),t));}
int tss_create(tss_t*k,tss_dtor_t d){return R(pthread_key_create(k,d));}
void tss_delete(tss_t k){pthread_key_delete(k);}
int tss_set(tss_t k,void*v){return R(pthread_setspecific(k,v));}
// コアの数。sysconf と std::thread::hardware_concurrency が、本当の数を答える (cc が --wrap=sysconf を付ける)
__attribute__((import_module("os9"),import_name("F$Cores"))) int F_Cores(void);
long __real_sysconf(int);
long __wrap_sysconf(int n){return n==_SC_NPROCESSORS_ONLN||n==_SC_NPROCESSORS_CONF?F_Cores():__real_sysconf(n);}
