// sort [-r]: 行を並べ替える
#include "os9.h"
static int rv;static int cmp(const void*a,const void*b){int r=strcmp(*(char**)a,*(char**)b);return rv?-r:r;}
int main(int ac,char**av){FILE*f=stdin;for(int i=1;i<ac;i++)if(!strcmp(av[i],"-r"))rv=1;else if(!(f=fopen(av[i],"r")))die(E_PNNF,av[i]);u32 n=0,c=1024;char**v=malloc(c*4);static char l[8192];while(fgets(l,8192,f)){if(n==c)v=realloc(v,(c*=2)*4);v[n++]=strdup(l);}qsort(v,n,4,cmp);for(u32 i=0;i<n;i++)fputs(v[i],stdout);return 0;}
