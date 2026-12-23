#include "os9.h"
int main(int ac,char**av){for(int i=1;i<ac;i++)printf("%s%s",i>1?" ":"",av[i]);putchar(10);return 0;}
