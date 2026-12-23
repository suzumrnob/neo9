// sleep 秒
#include "os9.h"
int main(int ac,char**av){if(ac>1)F_Sleep(atof(av[1])*1000);return 0;}
