/* SDL の malloc が使う鍵だけ。本物のスレッドがあるので、本当に鍵をかける (0 空き 1 使用中 2 待っている人がいる) */
typedef int pthread_mutex_t;typedef int pthread_t;typedef int pthread_mutexattr_t;
#define PTHREAD_MUTEX_INITIALIZER 0
static inline int pthread_mutex_lock(int*p){int c=__sync_val_compare_and_swap(p,0,1);if(c)do{if(c==2||__sync_val_compare_and_swap(p,1,2)!=0)__builtin_wasm_memory_atomic_wait32(p,2,-1);}while((c=__sync_val_compare_and_swap(p,0,2))!=0);return 0;}
static inline int pthread_mutex_unlock(int*p){if(__atomic_exchange_n(p,0,__ATOMIC_SEQ_CST)==2)__builtin_wasm_memory_atomic_notify(p,1);return 0;}
static inline int pthread_mutex_init(int*p,const void*a){*p=0;return 0;}
