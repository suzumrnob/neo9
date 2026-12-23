// merge ファイル...: つなげて標準出力へ
#include "os9.h"
int main(int ac,char**av){static char b[65536];for(int i=1;i<ac;i++){int f=I_Open(av[i],1),r;if(f<0)die(f,av[i]);while((r=I_Read(f,b,sizeof b))>0)I_Write(1,b,r);I_Close(f);}return 0;}
