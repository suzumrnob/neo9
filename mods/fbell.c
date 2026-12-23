// plot 用の副プログラム: 釣鐘の形
#include "os9.h"
EXPORT("f") double f(double x){return exp(-x*x/2);}
EXPORT("title") const char*title(void){return"y = exp(-x^2/2)";}
