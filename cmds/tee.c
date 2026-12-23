// tee ファイル...: 標準入力を標準出力とファイルの両方へ
#include "os9.h"
int main(int ac,char**av){static char b[65536];int f[16],n=0,r;for(int i=1;i<ac&&n<16;i++){f[n]=I_Create(av[i],2,0x10b);if(f[n]<0)die(f[n],av[i]);n++;}while((r=I_Read(0,b,sizeof b))>0){I_Write(1,b,r);for(int i=0;i<n;i++)I_Write(f[i],b,r);}return 0;}
