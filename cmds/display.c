// display 16進数...: その番号の文字を出す
#include "os9.h"
int main(int ac,char**av){for(int i=1;i<ac;i++)putchar(strtol(av[i],0,16));return 0;}
