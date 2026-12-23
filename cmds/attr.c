// attr ファイル [w -w e -e ...]: 属性を見る・変える
#include "os9.h"
int main(int ac,char**av){if(ac<2){puts("Usage: attr <file> [[-]s|e|w|r|pe|pw|pr]...");return 0;}Stat s;int r=I_Stat(av[1],1,&s);if(r<0)die(r,av[1]);int a=s.attr;static const char*N[]={"r","w","e","pr","pw","pe","s"};for(int i=2;i<ac;i++){int off=av[i][0]=='-';for(int k=0;k<7;k++)if(!strcmp(av[i]+off,N[k]))a=off?a&~(1<<k):a|1<<k;}if(a!=(int)s.attr&&(r=I_Attr(av[1],a))<0)die(r,av[1]);for(int b=0;b<8;b++)putchar(a>>(7-b)&1?"dsewrewr"[b]:'-');printf("  %s\n",av[1]);return 0;}
