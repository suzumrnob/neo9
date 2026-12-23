// pc: パソコンのプログラムを動かして、パイプでつなぐ。パソコンの側で許したものだけが動く (help pc)
#include "os9.h"
enum{OPEN=1,READ,WRITE,KILL,STAT,KEY,INFO};
static char b[65536];
static int tty(int p){Opt o;return I_GetStt(p,SS_Opt,&o)>=0&&o.type==3;}
// 標準入力をパソコンへ送る係 (子のプロセス)
static int feed(int s){int r;while((r=I_Read(0,b,sizeof b))>0)if(F_PC(WRITE,s,b,r)<0)return 0;F_PC(WRITE,s,b,0);return 0;}
int main(int ac,char**av){
    int i=1,j=0,t=0;const char*dir="";
    if(ac==3&&!strcmp(av[1],"-i"))return feed(atoi(av[2]));
    for(;i<ac&&av[i][0]=='-';i++){
        if(!strcmp(av[i],"-j"))j=1;
        else if(!strcmp(av[i],"-t"))t=1;
        else if(!strcmp(av[i],"-d")&&i+1<ac)dir=av[++i];
        else if(!strcmp(av[i],"-k")&&i+1<ac){if(F_PC(KEY,0,av[i+1],strlen(av[i+1]))<0)return 0x101;puts("つながりました");return 0;}
        else{fputs("使い方: pc [-j] [-d フォルダー] プログラム [引数...]   (help pc)\n",stderr);return 0x101;}
    }
    if(i>=ac){int n=F_PC(INFO,0,b,sizeof b);if(n>0)I_Write(1,b,n);puts("使い方: pc [-j] [-d フォルダー] プログラム [引数...]   (help pc)");return 0;}
    int n=snprintf(b,sizeof b,"%s%s%s%c%s",j?"j":"",t?"t":"",tty(0)&&tty(1)?"":"p",0,dir);
    for(;i<ac;i++){int k=strlen(av[i]);if(n+k+2>32000){fputs("pc: 引数が長すぎます\n",stderr);return 0x101;}b[n++]=0;memcpy(b+n,av[i],k);n+=k;}
    int s=F_PC(OPEN,0,b,n),r,st;if(s<0)return 0x101;
    if(!s)return 0;                                             // 窓のアプリは、開いたら待たない
    char p[32];int c=F_Fork("pc",p,snprintf(p,sizeof p,"-i %d",s),0);if(c<0)F_PC(WRITE,s,b,0);
    while((r=F_PC(READ,s,b,sizeof b))>0)if(I_Write(r>>20?2:1,b,r&0xfffff)<0){F_PC(KILL,s,0,0);break;}
    r=F_PC(STAT,s,0,0);
    if(c>0){F_Send(c,S_Kill);while((n=F_Wait(&st))>=0&&n!=c){}}
    return r?r|0x100:0;
}
