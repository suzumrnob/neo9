/* Qt が使う UNIX の関数のうち、WASI にないもの */
#ifndef N9COMPAT_H
#define N9COMPAT_H
#include <sys/stat.h>
#include <dirent.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#ifdef __cplusplus
extern "C" {
#endif
__attribute__((import_module("os9"),import_name("F$TZ"))) int n9_F_TZ(void);
static inline unsigned geteuid(void){return 0;}
static inline unsigned getuid(void){return 0;}
static inline unsigned getgid(void){return 0;}
static inline unsigned getegid(void){return 0;}
#ifndef O_LARGEFILE
#define O_LARGEFILE 0
#endif
#ifndef F_DUPFD
#define F_DUPFD 0
#endif
#ifndef F_DUPFD_CLOEXEC
#define F_DUPFD_CLOEXEC 0
#endif
static inline int dup2(int a,int b){return -1;}
static inline int dup(int a){return -1;}
static inline int pipe(int*a){return -1;}
static inline int kill(int p,int s){return 0;}
static inline unsigned umask(unsigned m){return 022;}
struct sigaction{void(*sa_handler)(int);int sa_flags,sa_mask;};
static inline int sigaction(int s,const struct sigaction*a,struct sigaction*o){return 0;}
static inline void tzset(void){}
static inline char*const*n9_tzname(void){static char a[2][12];static char*p[2]={a[0],a[1]};int z=n9_F_TZ();if(z==540){a[0][0]=a[1][0]='J';a[0][1]=a[1][1]='S';a[0][2]=a[1][2]='T';}else for(int i=0;i<2;i++){int m=z<0?-z:z;a[i][0]='U';a[i][1]='T';a[i][2]='C';a[i][3]=z<0?'-':'+';a[i][4]='0'+m/600;a[i][5]='0'+m/60%10;}return p;}
#define tzname (n9_tzname())
static inline struct tm*n9_localtime(const time_t*t){time_t u=*t+n9_F_TZ()*60;return gmtime(&u);}
static inline time_t n9_mktime(struct tm*t){return timegm(t)-n9_F_TZ()*60;}
#ifdef __cplusplus
}
#endif
#endif
