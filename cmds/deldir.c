// deldir ディレクトリ: 中身ごと消す
#include "os9.h"
static int n;
static void rm(const char*p){int f=I_Open(p,129);if(f<0){f=I_Delete(p,1);if(f<0)die(f,p);n++;return;}Dirent e;for(;I_Read(f,&e,64)==64;)if(e.fd&&strcmp(e.name,".")&&strcmp(e.name,"..")){char*q=malloc(strlen(p)+60);sprintf(q,"%s/%s",p,e.name);rm(q);free(q);}I_Close(f);f=I_Delete(p,1);if(f<0)die(f,p);n++;}
int main(int ac,char**av){if(ac<2){puts("Usage: deldir [-y] <directory>");return 0;}int y=!strcmp(av[1],"-y");const char*d=av[1+y];Stat s;int r=I_Stat(d,1,&s);if(r<0)die(r,d);if(!(s.attr&128))die(E_BPNam,d);if(!y){printf("Delete \"%s\" and everything in it (y/n)? ",d);char l[16];if(!fgets(l,16,stdin)||(l[0]|32)!='y')return 0;}rm(d);printf("%d deleted\n",n);return 0;}
