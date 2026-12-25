// history [数] / history -c: 前に打った行の一覧。シェルが /h0/SYS/history に残している
#include "os9.h"
int main(int ac,char**av){
  const char*F="/h0/SYS/history";int max=0;
  if(ac>1){if(!strcmp(av[1],"-c")){int r=I_Delete(F,1);if(r<0&&r!=-E_PNNF)die(r,F);I_SetStt(0,SS_Hist,(int)"");puts("前に打った行を全部消しました");return 0;}
    char*e;max=strtol(av[1],&e,10);if(*e||max<1){fprintf(stderr,"history: 使い方: history [数]    -c で全部消す\n  探すときは  history ! grep 文字  か、Ctrl+R\n");return 1;}}
  FILE*f=fopen(F,"r");if(!f){puts("まだありません");return 0;}
  static char l[4200];int n=0,i=0;while(fgets(l,sizeof l,f))n++;
  fclose(f);f=fopen(F,"r");if(!f)return 0;
  while(fgets(l,sizeof l,f))if(++i>n-max||!max)printf("%5d  %s",i,l);
  return 0;}
