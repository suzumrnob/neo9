// free: ディスクの空き
#include "os9.h"
int main(int ac,char**av){Sysinfo i;F_GInfo(&i);printf("\"%s\"  /h0\nCapacity: %u blocks of %u bytes (%u MB)\nFree    : %u blocks (%.1f MB)\n",i.name,i.blocks,i.bsz,i.blocks>>8,i.free,i.free/256.);return 0;}
