#include "os9.h"
int main(int ac,char**av){for(int i=1;i<ac;i++){int r=I_MakDir(av[i]);if(r<0)die(r,av[i]);}return 0;}
