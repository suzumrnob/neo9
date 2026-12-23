// list ファイル...: 文字のファイルを表示する (名前がなければ標準入力)
#include "os9.h"
static char b[65536];static void cp(int f){int r;while((r=I_Read(f,b,sizeof b))>0)if((r=I_Write(1,b,r))<0)F_Exit(-r);}
int main(int ac,char**av){if(ac<2)cp(0);for(int i=1;i<ac;i++){int f=I_Open(av[i],1);if(f<0)die(f,av[i]);cp(f);I_Close(f);}return 0;}
