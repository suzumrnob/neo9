// plot 用の副プログラム: sin
#include "os9.h"
EXPORT("f") double f(double x){return sin(x);}
EXPORT("title") const char*title(void){return"y = sin(x)";}
