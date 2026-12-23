// help [命令]: 命令の一覧と説明 (/h0/SYS/help)
#include "os9.h"
int main(int ac,char**av){FILE*f=fopen("/h0/SYS/help","r");if(!f)die(E_PNNF,"/h0/SYS/help");char l[512];int on=ac<2,hit=0;while(fgets(l,512,f)){if(ac<2){if(l[0]=='@')break;fputs(l,stdout);continue;}if(l[0]=='@'){l[strlen(l)-1]=0;on=0;for(char*p=l+1;*p;){char*e=strchr(p,' ');if(e)*e=0;if(!strcasecmp(p,av[1]))on=hit=1;if(!e)break;p=e+1;}continue;}if(on)fputs(l,stdout);}if(ac>1&&!hit)printf("%s: no help\n",av[1]);return 0;}
