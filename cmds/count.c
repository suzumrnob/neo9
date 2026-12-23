// count [ファイル...]: 行・語・バイトを数える
#include "os9.h"
static void go(int f,const char*n){static u8 b[65536];double l=0,w=0,c=0;int r,in=0;while((r=I_Read(f,b,sizeof b))>0){c+=r;for(int i=0;i<r;i++){if(b[i]==10)l++;if(b[i]<=32)in=0;else if(!in)in=1,w++;}}printf("%8.0f lines %8.0f words %10.0f bytes  %s\n",l,w,c,n);}
int main(int ac,char**av){if(ac<2)go(0,"");for(int i=1;i<ac;i++){int f=I_Open(av[i],1);if(f<0)die(f,av[i]);go(f,av[i]);I_Close(f);}return 0;}
