// grep [-i] [-n] [-v] 文字 [ファイル...]: その文字を含む行
#include "os9.h"
static char*w,l[8192],m[8192];static int ic,num,inv,many;
static void go(FILE*f,const char*n){int k=0;while(fgets(l,8192,f)){k++;char*s=l;if(ic){int i=0;for(;l[i];i++)m[i]=tolower(l[i]);m[i]=0;s=m;}if(!strstr(s,w)==!inv)continue;if(many)printf("%s:",n);if(num)printf("%d:",k);fputs(l,stdout);if(!strchr(l,10))putchar(10);}}
int main(int ac,char**av){int i=1;for(;i<ac&&av[i][0]=='-';i++)for(char*p=av[i]+1;*p;p++)if(*p=='i')ic=1;else if(*p=='n')num=1;else if(*p=='v')inv=1;if(i>=ac){puts("Usage: grep [-i] [-n] [-v] <text> [file...]");return 0;}w=av[i++];if(ic)for(char*p=w;*p;p++)*p=tolower(*p);many=ac-i>1;if(i>=ac)go(stdin,"");for(;i<ac;i++){FILE*f=fopen(av[i],"r");if(!f){Stat s;if(I_Stat(av[i],1,&s)>=0)continue;die(E_PNNF,av[i]);}go(f,av[i]);fclose(f);}return 0;}
