// del [-x] ファイル...: 消す
#include "os9.h"
int main(int ac,char**av){int x=1,st=0;if(ac<2){puts("Usage: del [-x] <file>...");return 0;}for(int i=1;i<ac;i++){if(!strcmp(av[i],"-x")){x=4;continue;}Stat s;int r=I_Stat(av[i],x,&s);if(r>=0)r=s.attr&128?-E_FNA:I_Delete(av[i],x);if(r<0){fprintf(stderr,"%s: ERROR #%d - %s\n",av[i],-r,errmsg(-r));const char*h=errhint(-r);if(*h)fprintf(stderr,"  %s\n",h);st=-r|0x100;}}F_Exit(st);}
