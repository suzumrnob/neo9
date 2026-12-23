// time 命令 [引数...]: 命令を実行して、かかった時間を出す
#include "os9.h"
int main(int ac,char**av){if(ac<2){puts("Usage: time <command> [args...]");return 0;}char b[8192];int n=0;for(int i=2;i<ac&&n<8000;i++)n+=snprintf(b+n,8192-n,strchr(av[i],' ')?"%s\"%s\"":"%s%s",i>2?" ":"",av[i]);double t=F_Tick();int p=F_Fork(av[1],b,n,0),st;if(p<0)die(p,av[1]);I_SetStt(2,SS_Fg,p);while(F_Wait(&st)!=p){}fprintf(stderr,"%.1f ms\n",F_Tick()-t);return st;}
