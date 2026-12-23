// mfree: システムのメモリーの空き
#include "os9.h"
int main(int ac,char**av){Sysinfo i;F_GInfo(&i);printf("Module heap : %8u KB free of %u KB\nKernel space: %8u KB\nCurrent process: %u KB\nIdle workers: %u\n",i.heapfree>>10,i.heap>>10,i.kpages*64,(u32)__builtin_wasm_memory_size(0)*64,i.idle);return 0;}
