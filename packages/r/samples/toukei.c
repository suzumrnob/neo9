#include <stdio.h>
#include "r.h"
int main(void){
    double x[]={1,2,3,4,5,6},y[]={2.1,3.9,6.2,7.8,10.1,12.2};
    printf("mean %g sd %g cor %g\n",r_mean(x,6),r_sd(y,6),r_cor(x,y,6));
    puts(r_text("summary(c(1,2,3))"));
    if(!r_text("nothing(1)"))printf("E: %s\n",r_error());
    r_plot(x,y,6,"C");puts("plot ok");return 0;
}
