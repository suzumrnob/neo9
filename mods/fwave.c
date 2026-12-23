// plot 用の副プログラム: 弱まっていく波
#include "os9.h"
EXPORT("f") double f(double x){return x?sin(x*4)/(x*4):1;}
EXPORT("title") const char*title(void){return"y = sin(4x)/4x";}
