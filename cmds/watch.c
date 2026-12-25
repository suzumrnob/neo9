// watch: ファイルが変わるたびに、命令を動かし直す (watchexec と同じ考え方)。-n なら、決まった間ごと (Linux の watch と同じ)
//   watch prove test            今のディレクトリのソースを保存するたび
//   watch -w game.goose goose game.goose    そのファイルだけを見る
//   watch -n 2 procs            2 秒ごと
// 動いている途中で変わったら、止めてから動かし直す
#include "os9.h"
typedef struct{char*n;double m,s;}Ent;
#define MAXF 4000
static Ent*now,*old;static int nn,no,over;
static char*watchd[32];static int nw;static const char*exts="c,h,cc,cpp,cxx,hpp,goose,rb,b09,bas,pas,mod,def,glsl,wgsl,json";
static volatile int stopf;static void onsig(int s){if(s==S_Intrpt||s==S_Abort)stopf=1;}
static int extok(const char*n){const char*e=strrchr(n,'.');if(!e||!e[1])return 0;e++;int l=strlen(e);for(const char*p=exts;*p;){const char*q=p;while(*q&&*q!=',')q++;if(q-p==l){int i=0;while(i<l&&tolower(p[i])==tolower(e[i]))i++;if(i==l)return 1;}p=*q?q+1:q;}return 0;}
static void put(const char*p,const Stat*s){if(nn==MAXF){over=1;return;}now[nn].n=strdup(p);now[nn].m=s->mtime;now[nn++].s=s->size;}
static void walk(const char*d,int dep){if(dep>12||over)return;int f=I_Open(d,129);if(f<0)return;Stat s;I_GetStt(f,SS_FD,&s);int n=s.size/64;Dirent*v=malloc(n*64+64);n=I_Read(f,v,n*64)/64;I_Close(f);
  for(int i=0;i<n&&!over;i++){if(!v[i].fd||v[i].name[0]=='.')continue;char p[512];snprintf(p,512,"%s%s%s",strcmp(d,".")?d:"",strcmp(d,".")?"/":"",v[i].name);if(I_Stat(p,1,&s)<0)continue;if(s.attr&128)walk(p,dep+1);else if(extok(p))put(p,&s);}free(v);}
// 今の様子を調べる
static void scan(void){for(int i=0;i<no;i++)free(old[i].n);Ent*t=old;old=now;now=t;no=nn;nn=0;if(!nw)walk(".",0);for(int i=0;i<nw;i++){Stat s;if(I_Stat(watchd[i],1,&s)<0)continue;if(s.attr&128)walk(watchd[i],0);else put(watchd[i],&s);}}
// 前と違うファイルの名前。なければ 0
static const char*diff(void){for(int i=0;i<nn;i++){int k=i<no&&!strcmp(old[i].n,now[i].n)?i:-1;for(int j=0;k<0&&j<no;j++)if(!strcmp(old[j].n,now[i].n))k=j;if(k<0||old[k].m!=now[i].m||old[k].s!=now[i].s)return now[i].n;}
  if(nn<no)for(int j=0;j<no;j++){int k=0;while(k<nn&&strcmp(old[j].n,now[k].n))k++;if(k==nn)return old[j].n;}return 0;}
static int run(int n,char**w){int z=16;for(int i=0;i<n;i++)z+=strlen(w[i])+3;char*b=malloc(z),*p=b;memcpy(p,"-c \"",4);p+=4;for(int i=0;i<n;i++){int q=!*w[i];for(const char*s=w[i];*s;s++)if(strchr(" \t;&!|<>()",*s))q=1;if(n==1)q=0;if(i)*p++=' ';if(q)*p++=1;for(const char*s=w[i];*s;s++)*p++=*s=='"'?1:*s;if(q)*p++=1;}*p++='"';*p=0;fflush(stdout);int r=F_Fork("shell",b,p-b,0);free(b);if(r<0)die(r,"shell");I_SetStt(2,SS_Fg,r);return r;}
static int state(int p,int*par){Prdsc*d=malloc(sizeof*d);int r=F_GPrDsc(p,d)<0?0:d->state;if(par)*par=d->lead?-1:(int)d->ppid;free(d);return r;}
// 子も孫も止める
static void killall(int p){for(int i=2;i<64;i++){int q;if(i!=p&&state(i,&q)&&q==p)killall(i);}F_Send(p,S_Kill);}
static int reap(int p){for(;;){int st,r=F_Wait(&st);if(r==p)return st;if(r<0&&r!=-E_Signal)return 0;}}
int main(int ac,char**av){
  double every=0;int i=1,clear=0;
  for(;i<ac&&av[i][0]=='-'&&av[i][1];i++){char o=av[i][1];if(!strcmp(av[i],"-c")){clear=1;continue;}if(!strchr("nwe",o)||av[i][2]){fprintf(stderr,"watch: %s は使えません。使えるのは -w -e -n -c です (help watch)\n",av[i]);return 1;}
    if(++i>=ac){fprintf(stderr,"watch: -%c のあとに%sを書いてください (help watch)\n",o,o=='n'?"秒数":o=='w'?"見張るファイルかディレクトリ":"名前の終わり (例 rb,txt)");return 1;}
    if(o=='n'){every=atof(av[i]);if(every<0.1){fprintf(stderr,"watch: 秒数は 0.1 以上にしてください: %s\n",av[i]);return 1;}}else if(o=='e')exts=av[i];else{Stat s;int r=I_Stat(av[i],1,&s);if(r<0)die(r,av[i]);if(nw<32)watchd[nw++]=av[i];}}
  if(i>=ac){puts("watch [-w ファイル] 命令...   保存するたびに命令を動かし直します\n  watch prove test       今のディレクトリのソースが変わるたび\n  watch -n 2 procs       2 秒ごと。くわしくは help watch");return 0;}
  if(every&&nw){fputs("watch: -n (何秒ごと) と -w (変わったとき) は、どちらか 1 つにしてください\n",stderr);return 1;}
  char cmd[200];int n=0;cmd[0]=0;for(int k=i;k<ac&&n<190;k++)n+=snprintf(cmd+n,200-n,"%s%s",k>i?" ":"",av[k]);
  F_Icpt(onsig);
  if(every){while(!stopf){printf("\x1b[2J\x1b[H\x1b[90m%g 秒ごと: %s   (Ctrl+C で終わり)\x1b[0m\n",every,cmd);int p=run(ac-i,av+i);double t=F_Tick();while(!stopf&&state(p,0)!=3)F_Sleep(20);if(stopf)killall(p);reap(p);while(!stopf&&F_Tick()-t<every*1000)F_Sleep(every*1000-(F_Tick()-t)+1);}exit(0x203);}
  now=calloc(MAXF,sizeof(Ent));old=calloc(MAXF,sizeof(Ent));scan();
  if(over){fprintf(stderr,"watch: 見張るファイルが多すぎます (%d 個まで)。chd で作業するディレクトリへ移るか、-w でしぼってください\n",MAXF);return 1;}
  if(!nn){fprintf(stderr,"watch: 見張るソースがありません。chd でソースのある所へ移るか、-w ファイル で指してください\n");return 1;}
  for(;;){if(clear)printf("\x1b[2J\x1b[H");int p=run(ac-i,av+i),busy=1;const char*c=0;
    for(;;){F_Sleep(busy?60:200);if(stopf)break;if(busy&&state(p,0)==3){int st=reap(p)&255;busy=0;Tm t;timeof(F_Time(),&t);if(st)printf("\x1b[91m-- %02d:%02d:%02d 失敗 (%d)。",t.h,t.mi,t.s,st);else printf("\x1b[92m-- %02d:%02d:%02d 成功。",t.h,t.mi,t.s);printf("\x1b[90m保存を待っています (Ctrl+C で終わり)\x1b[0m\n");fflush(stdout);}
      scan();if((c=diff()))break;}
    if(busy){killall(p);reap(p);}if(stopf)exit(0x203);   // Ctrl+C で止まった印 (&& や || の次へ進まない)
    // 続けて書かれることがあるので、少し待ってからまとめて 1 回にする
    char nm[300];snprintf(nm,300,"%s",c);F_Sleep(80);scan();printf("\x1b[96m-- %s が変わりました\x1b[0m\n",nm);}
}
