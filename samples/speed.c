// 速さの測定。同じものをパソコンの clang -O3 と比べると、ほぼ同じ速さになります
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
static double now(){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e3+t.tv_nsec/1e6;}
__attribute__((noinline)) int fib(int n){return n<2?n:fib(n-1)+fib(n-2);}
typedef struct{double x,y,z,vx,vy,vz,m;}B;
__attribute__((noinline)) double nbody(int n){B b[5]={{0,0,0,0,0,0,39.47},{4.84,-1.16,-.10,.606,2.81,-.02,.037},{8.34,4.12,-.4,-1.01,1.82,.008,.011},{12.89,-15.11,-.22,1.08,.86,-.01,.0017},{15.37,-25.9,.179,.979,.594,-.034,.002}};for(int s=0;s<n;s++){for(int i=0;i<5;i++)for(int j=i+1;j<5;j++){double dx=b[i].x-b[j].x,dy=b[i].y-b[j].y,dz=b[i].z-b[j].z,d=dx*dx+dy*dy+dz*dz,g=.01/(d*sqrt(d));b[i].vx-=dx*b[j].m*g;b[i].vy-=dy*b[j].m*g;b[i].vz-=dz*b[j].m*g;b[j].vx+=dx*b[i].m*g;b[j].vy+=dy*b[i].m*g;b[j].vz+=dz*b[i].m*g;}for(int i=0;i<5;i++){b[i].x+=.01*b[i].vx;b[i].y+=.01*b[i].vy;b[i].z+=.01*b[i].vz;}}return b[0].x;}
static float A[512][512],C[512][512],D[512][512];
__attribute__((noinline)) void mat(){memset(D,0,sizeof D);for(int i=0;i<512;i++)for(int k=0;k<512;k++){float a=A[i][k];for(int j=0;j<512;j++)D[i][j]+=a*C[k][j];}}
static unsigned char s[1000001];
__attribute__((noinline)) int sieve(){memset(s,0,sizeof s);int c=0;for(int i=2;i<=1000000;i++)if(!s[i]){c++;for(int j=i+i;j<=1000000;j+=i)s[j]=1;}return c;}
static int cmp(const void*a,const void*b){int x=*(int*)a,y=*(int*)b;return x<y?-1:x>y;}
__attribute__((noinline)) int mandel(){int t=0;for(int y=0;y<400;y++)for(int x=0;x<400;x++){double cr=x/200.-1.5,ci=y/200.-1,a=0,b=0;int i=0;for(;i<500&&a*a+b*b<4;i++){double q=a*a-b*b+cr;b=2*a*b+ci;a=q;}t+=i;}return t;}
int main(){double t;int r=0;double q=0;
#define T(n,e) t=now();e;printf("%-8s %8.1f ms\n",n,now()-t)
T("fib40",r+=fib(40));T("nbody",q+=nbody(2000000));for(int i=0;i<512;i++)for(int j=0;j<512;j++)A[i][j]=i+j,C[i][j]=i-j;T("matmul",for(int k=0;k<20;k++)mat());q+=D[3][5];T("sieve",for(int k=0;k<50;k++)r+=sieve());T("mandel",for(int k=0;k<5;k++)r+=mandel());int*v=malloc(4000000*4);unsigned z=1;for(int i=0;i<4000000;i++)v[i]=(z=z*1103515245+12345)>>4;T("qsort4M",qsort(v,4000000,4,cmp));
/* 一度しか呼ばれない関数の中の長いループ */t=now();{unsigned h=1;double x=0;for(int i=0;i<300000000;i++){h=h*31+(i^(h>>7));if((h&1023)==0)x+=h;}printf("%-8s %8.1f ms\n","mainloop",now()-t);q+=x;}
printf("%d %g\n",r,q);return 0;}
