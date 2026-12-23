// procs: 動いているプロセスの一覧
#include "os9.h"
int main(int ac,char**av){static const char*S[]={"","queue","run","dead"};static Prdsc d;double now=F_Time();puts(" ID Prnt Prty State   Mem     Calls   Age Module");for(int i=1;i<64;i++){if(F_GPrDsc(i,&d)<0||!d.state)continue;const char*s=S[d.state];if(d.state==2&&d.wait)s="sleep";double a=(now-d.t0)/1000;printf("%3d %4d %4d %-5s %4uk %9u %4.0fs %s%s\n",i,d.ppid,d.prio,s,d.mem,d.calls,a<0?0:a,d.name,d.lead?" (スレッド)":"");}return 0;}
