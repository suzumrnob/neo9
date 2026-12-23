// load ファイル...: モジュールをメモリーに読み込んで置いておく
#include "os9.h"
int main(int ac,char**av){for(int i=1;i<ac;i++){int r=F_Load(av[i]);if(r<0)die(r,av[i]);}return 0;}
