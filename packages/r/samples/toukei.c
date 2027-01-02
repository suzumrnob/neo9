// run: cc -I/h0/PKG/r toukei.c /h0/PKG/r/rlib.c -o toukei; toukei
#include <stdio.h>
#include "r.h"
int main(void){
    double x[]={1,2,3,4,5,6},y[]={2.1,3.9,6.2,7.8,10.1,12.2};
    printf("mean %g sd %g cor %g\n",r_mean(x,6),r_sd(y,6),r_cor(x,y,6));
    RLine l=r_lm(x,y,6);printf("y = %g + %g x   r2 %g\n",l.intercept,l.slope,l.r2);
    printf("p %g\n",r_t_test(x,6,y,6).p);
    printf("90%% %g   round %g   upper %s\n",r_quantile(x,6,0.9),r_round(3.14159,2),r_toupper("neo9"));
    puts(r_text("summary(c(1,2,3))"));
    if(!r_text("nothing(1)"))printf("E: %s\n",r_error());
    r_plot(x,y,6,"C");puts("plot ok");return 0;
}
