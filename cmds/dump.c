// dump: 16 進と文字で中身を見る
//   dump ファイル | dump -m モジュール | dump -p プロセス番号 [番地 [長さ]] | dump -s [番地 [長さ]] (システム)
#include "os9.h"
static int same;static void row(u32 a,u8*b,int n,int full){static u8 pv[16];static int has;if(full&&has&&n==16&&!memcmp(pv,b,16)){if(!same++)puts("*");return;}same=0;has=n==16;memcpy(pv,b,n);printf("%08X ",a);for(int i=0;i<16;i++){if(i==8)putchar(32);if(i<n)printf(" %02X",b[i]);else printf("   ");}printf("  ");for(int i=0;i<n;i++)putchar(isprint(b[i])?b[i]:'.');putchar(10);}
int main(int ac,char**av){static u8 b[65536];int mode=0,pid=0,i=1;if(ac>1&&av[1][0]=='-'){mode=av[1][1];i=2;}if(ac<2||mode&&mode!='s'&&i>=ac){puts("Usage: dump <file>\n       dump -m <module>\n       dump -p <pid> [address [length]]\n       dump -s [address [length]]");return 0;}
if(!mode){int f=I_Open(av[1],1);if(f<0)f=I_Open(av[1],129);if(f<0)die(f,av[1]);u32 a=0;int r;while((r=I_Read(f,b,sizeof b))>0){for(int k=0;k<r;k+=16)row(a+k,b+k,r-k<16?r-k:16,1);a+=r;}return 0;}
u32 a=0,n=256,base=0;if(mode=='m'){static Moddr d[256];int k=F_GModDr(d,sizeof d),j=0;for(;j<k&&strcasecmp(d[j].name,av[i]);j++){}if(j==k)die(E_MNF,av[i]);base=d[j].ptr;n=d[j].size;}else if(mode=='p')pid=atoi(av[i++]);if(mode=='m')i++;
if(i<ac)a=strtol(av[i],0,16);if(i+1<ac)n=strtol(av[i+1],0,0);while(n){int r=F_CpyMem(pid,base+a,n<65536?n:65536,b);if(r<0)die(r,0);if(!r)break;for(int k=0;k<r;k+=16)row(a+k,b+k,r-k<16?r-k:16,1);a+=r;n-=r;}return 0;}
