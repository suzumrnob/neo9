// more [ファイル]: 1 画面ずつ見る。空白で次の画面、Enter で 1 行、q でやめる
#include "os9.h"
int main(int ac,char**av){FILE*f=stdin;if(ac>1&&!(f=fopen(av[1],"r")))die(E_PNNF,av[1]);Opt o={3,0,80,25,1};int t=I_Open("/term",3);I_Close(t);t=2;I_GetStt(2,SS_Opt,&o);int n=0;static char l[8192];while(fgets(l,8192,f)){fputs(l,stdout);n+=1+(dwidth(l)-1)/(int)o.cols;if(n>=(int)o.rows-1){fflush(stdout);fputs("\x1b[7m more \x1b[0m",stderr);char c=0;I_SetStt(t,SS_Opt,0);int r=I_Read(t,&c,1);I_SetStt(t,SS_Opt,1);fputs("\r\x1b[K",stderr);if(r<=0||c=='q'||c==3||c==27)break;n=c==13?n-1:0;}}return 0;}
