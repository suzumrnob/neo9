// date: 今の日付と時刻
#include "os9.h"
int main(int ac,char**av){static const char*M[]={"January","February","March","April","May","June","July","August","September","October","November","December"},*W[]={"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"};Tm t;timeof(F_Time(),&t);printf("%s, %s %d, %d  %02d:%02d:%02d\n",W[t.wd],M[t.mo-1],t.d,t.y,t.h,t.mi,t.s);return 0;}
