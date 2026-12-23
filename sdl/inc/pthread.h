/* SDL の malloc が鍵に使う分だけ。プロセスの中のスレッドは 1 つなので、何もしない */
typedef int pthread_mutex_t;typedef int pthread_t;typedef int pthread_mutexattr_t;
#define PTHREAD_MUTEX_INITIALIZER 0
#define pthread_self() 1
#define pthread_equal(a,b) 1
#define pthread_mutex_lock(m) 0
#define pthread_mutex_unlock(m) 0
#define pthread_mutex_trylock(m) 0
#define pthread_mutex_init(m,a) 0
#define pthread_mutexattr_init(a) 0
#define pthread_mutexattr_destroy(a) 0
#define sched_yield() 0
