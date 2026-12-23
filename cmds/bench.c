// bench: neo9 の速さを測る
#include "os9.h"
static double t0;static void go(){fflush(stdout);t0=F_Tick();}static double el(){return F_Tick()-t0;}
static char b[1<<20];
int main(int ac,char**av){if(ac>1&&!strcmp(av[1],"-sink")){while(I_Read(0,b,65536)>0){}return 0;}
puts("neo9 bench");int n;
{static u8 s[1000001];go();int c=0;for(int r=0;r<50;r++){memset(s,0,sizeof s);c=0;for(int i=2;i<=1000000;i++)if(!s[i]){c++;for(int j=i+i;j<=1000000;j+=i)s[j]=1;}}printf("Sieve 1..1000000 x50  %8.1f ms   (%d primes)\n",el(),c);}
{go();double x=0;for(int i=1;i<=100000000;i++)x+=1./((double)i*i);printf("Float loop x100M      %8.1f ms   (pi=%.8f)\n",el(),sqrt(x*6));}
{go();n=1000000;for(int i=0;i<n;i++)F_ID();double e=el();printf("System call F$ID      %8.1f ns   each\n",e*1e6/n);}
{go();n=200000;int p=I_Open("/nil",2);for(int i=0;i<n;i++)I_Write(p,b,1);double e=el();printf("System call I$Write   %8.1f ns   each\n",e*1e6/n);I_Close(p);}
{for(int i=0;i<3;i++){F_Fork("sleep","",0,0);F_Wait(0);}go();n=200;for(int i=0;i<n;i++){if(F_Fork("sleep","",0,0)<0)break;F_Wait(0);}double e=el();printf("Fork + exit + wait    %8.1f us   each\n",e*1e3/n);}
{int rw[2];I_Pipe(rw);int sv=I_Dup(0);I_Close(0);I_Dup(rw[0]);I_Close(rw[0]);F_Fork("bench","-sink",5,0);I_Close(0);I_Dup(sv);I_Close(sv);go();for(int i=0;i<256;i++)I_Write(rw[1],b,1<<20);I_Close(rw[1]);F_Wait(0);double e=el();printf("Pipe 256 MB           %8.0f MB/s\n",256e3/e);}
{I_Delete("bench.tmp",1);int f=I_Create("bench.tmp",3,3);if(f>=0){go();int k=0;for(;k<32;k++)if(I_Write(f,b,1<<20)<0)break;double w=el();I_Seek(f,0,0);go();for(int i=0;i<k;i++)I_Read(f,b,1<<20);printf("File  32 MB write/read%8.0f MB/s %.0f MB/s\n",k*1e3/w,k*1e3/el());I_Close(f);I_Delete("bench.tmp",1);}}
{go();for(int i=0;i<200;i++)F_Send(F_ID(),S_Wake);printf("Signal F$Send         %8.1f us   each\n",el()*1e3/200);}
return 0;}
