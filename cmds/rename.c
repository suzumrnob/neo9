// rename 前 後: 名前を変える。後がディレクトリならそこへ移す
#include "os9.h"
int main(int ac,char**av){if(ac!=3){puts("Usage: rename <old> <new>");return 0;}int r=I_Rename(av[1],av[2]);if(r<0)die(r,av[1]);return 0;}
