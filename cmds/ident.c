// ident [-m] [-x] 名前: モジュールの見出しを見る。-m メモリーの中、-x 実行ディレクトリ
#include "os9.h"
typedef struct __attribute__((packed)){u16 sync;u8 type,attr,ed,rsv;char name[32];u32 size,mem,crc;}Mh;
static void show(u8*b,u32 n){while(n>=65){Mh h;memcpy(&h,b+15,sizeof h);if(h.sync!=0xcd87||h.size>n)die(E_BMID,0);u32 c=F_CRC(b+15+sizeof h,h.size-15-sizeof h);printf("Module name : %s\nModule size : %u ($%X)\nModule CRC  : $%08X (%s)\nType/Lang   : %s / WebAssembly\nAttr/Rev    : %s, %d\nEdition     : %d\nMemory      : %u KB\n",h.name,h.size,h.size,h.crc,c==h.crc?"Good":"Bad",h.type>>4==1?"Program":h.type>>4==2?"Subroutine":"Data",h.attr&128?"re-entrant":"non-shareable",h.attr&15,h.ed,h.mem*64);b+=h.size;n-=h.size;if(n)putchar(10);}}
int main(int ac,char**av){int m=0,x=1;char*n=0;for(int i=1;i<ac;i++)if(!strcmp(av[i],"-m"))m=1;else if(!strcmp(av[i],"-x"))x=5;else n=av[i];if(!n){puts("Usage: ident [-m] [-x] <name>");return 0;}
if(m){static Moddr d[256];int k=F_GModDr(d,sizeof d);for(int i=0;i<k;i++)if(!strcasecmp(d[i].name,n)){u8*b=malloc(d[i].size);for(u32 o=0;o<d[i].size;){int r=F_CpyMem(0,d[i].ptr+o,d[i].size-o,b+o);if(r<=0)break;o+=r;}show(b,d[i].size);return 0;}die(E_MNF,n);}
int f=I_Open(n,x);if(f<0)die(f,n);Stat s;I_GetStt(f,SS_FD,&s);u8*b=malloc(s.size+1);int r=I_Read(f,b,s.size);if(r<65)die(E_BMID,n);show(b,r);return 0;}
