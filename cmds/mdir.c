// mdir [-e]: メモリーにあるモジュールの一覧
#include "os9.h"
static Moddr m[256];static int cmp(const void*a,const void*b){return strcasecmp(((Moddr*)a)->name,((Moddr*)b)->name);}
int main(int ac,char**av){int n=F_GModDr(m,sizeof m),e=ac>1;qsort(m,n,sizeof*m,cmp);if(e){printf("Address     Size Type Rev Link  CRC      Name\n");for(int i=0;i<n;i++)printf("%08x %7u  %s %3d %4d  %08x %s\n",m[i].ptr,m[i].size,m[i].type>>4==1?"Prog":m[i].type>>4==2?"Sbrt":"Data",m[i].attr&15,m[i].link,m[i].crc,m[i].name);}else{puts("  Module Directory");int c=0;for(int i=0;i<n;i++){printf("%-12s",m[i].name);if(++c%6==0)putchar(10);}if(c%6)putchar(10);}return 0;}
