// spin [秒]: ひたすら計算し続ける (kill や Ctrl+C、複数コアを試すためのもの)
#include "os9.h"
int main(int ac,char**av){double t=ac>1?atof(av[1])*1000:0,s=F_Tick();volatile double x=0;for(;;){for(int i=0;i<10000000;i++)x+=i;if(t&&F_Tick()-s>t)return 0;while(!t)x+=1;}}
