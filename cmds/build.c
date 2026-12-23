// build ファイル: 打った行をそのままファイルにする。何も打たずに Enter で終わり
#include "os9.h"
int main(int ac,char**av){if(ac<2){puts("Usage: build <file>");return 0;}int f=I_Create(av[1],2,0x0b);if(f<0)die(f,av[1]);char l[4096];Opt o;int t=I_GetStt(0,SS_Opt,&o)>=0&&o.type==3;for(;;){if(t)I_Write(1,"? ",2);int r=I_ReadLn(0,l,4096);if(r<=0||t&&r==1)break;r=I_Write(f,l,r);if(r<0)die(r,av[1]);}return 0;}
