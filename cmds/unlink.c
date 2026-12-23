// unlink モジュール...: リンクを 1 つ減らす (0 になると消える)
#include "os9.h"
int main(int ac,char**av){for(int i=1;i<ac;i++){int r=F_UnLoad(av[i]);if(r<0)die(r,av[i]);}return 0;}
