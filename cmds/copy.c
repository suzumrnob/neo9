// copy 元... 先: ファイルを写す。先がディレクトリならその中へ
#include "os9.h"
static char b[262144];
static void one(const char*a,const char*t){int f=I_Open(a,1);if(f<0)die(f,a);Stat s;int d=I_GetStt(f,SS_FD,&s);int g=I_Create(t,2,0x100|(d>=0?s.attr&127:0x0b));if(g<0)die(g,t);int r;while((r=I_Read(f,b,sizeof b))>0){r=I_Write(g,b,r);if(r<0)die(r,t);}I_Close(f);I_Close(g);}
int main(int ac,char**av){if(ac<3){puts("Usage: copy <from>... <to>");return 0;}char*t=av[ac-1];Stat s;int dir=I_Stat(t,1,&s)>=0&&s.attr&128;if(ac>3&&!dir)die(E_BPNam,t);for(int i=1;i<ac-1;i++){char p[512];const char*n=strrchr(av[i],'/');n=n?n+1:av[i];snprintf(p,512,"%s/%s",t,n);Stat q,u;if(I_Stat(av[i],1,&q)>=0&&I_Stat(dir?p:t,1,&u)>=0&&q.fd==u.fd)die(E_CEF,t);one(av[i],dir?p:t);if(ac>3)puts(av[i]);}return 0;}
