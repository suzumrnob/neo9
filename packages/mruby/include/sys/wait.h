/* 子プロセスの待ち方と dup。中身は gems/hal-neo9-io にある */
#ifndef NEO9_SYS_WAIT_H
#define NEO9_SYS_WAIT_H
#include <sys/types.h>
#define WNOHANG 1
#define WEXITSTATUS(s) (((s) >> 8) & 255)
#define WIFEXITED(s) 1
pid_t waitpid(pid_t pid, int *status, int options);
int dup(int fd);
#endif
