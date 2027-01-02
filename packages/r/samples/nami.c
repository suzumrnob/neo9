// run: cc -I/h0/PKG/r nami.c /h0/PKG/r/rlib.c -o nami; nami
#include <stdio.h>
#include <math.h>
#include "r.h"
static double f(double x,double y){double r=sqrt(x*x+y*y);return r<1e-9?1:sin(r)/r;}
int main(void){r_begin3d("sin(r)/r (C)");r_surface3d(f,-10,10,-10,10);puts(r_show3d()?"ok":"ng");return 0;}
