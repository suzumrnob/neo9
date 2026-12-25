// shell: neo9 のシェル。書き方は OS-9 のもの
//   < 標準入力  > 標準出力  >> 標準エラー  >+ 追加  ! (|) パイプ  & 裏で  ; 続けて  ( ) まとめて  #16k メモリー
//   && 成功したら次へ  || 失敗したら次へ  alias 名前=命令
#include "os9.h"
static int echo,stop=1,inter,last;static char cwd[256];
static int bg[64],nbg;
static void onsig(int s){(void)s;}
static void err(int e){if(e<0)e=-e;if(!e)return;const char*m=errmsg(e),*h;if(*m=='U'&&e!=E_UnkSvc){fprintf(stderr,"ERROR #%d (プログラムが %d を返して終わりました。0 以外は失敗の印です)\n",e,e);return;}fprintf(stderr,"ERROR #%d - %s\n",e,m);h=errhint(e);if(*h)fprintf(stderr,"  %s\n",h);}
// ----- 語 -----
#define MAXW 512
typedef struct{char*w[MAXW];int n;char*in,*out,*er;int app,mem;}Cmd;
static char pool[65536];static int pp;
static char*keep(const char*s,int n){if(pp+n+1>(int)sizeof pool)return pool;char*r=pool+pp;memcpy(r,s,n);r[n]=0;pp+=n+1;return r;}
static int match(const char*p,const char*s){for(;*p;p++,s++){if(*p=='*'){while(*p=='*')p++;for(;;s++){if(match(p,s))return 1;if(!*s)return 0;}}if(!*s)return 0;if(*p!='?'&&tolower(*p)!=tolower(*s))return 0;}return!*s;}
static int cmp(const void*a,const void*b){return strcasecmp(*(char**)a,*(char**)b);}
// * ? を名前に広げる
static void glob(Cmd*c,char*w){char*sl=strrchr(w,'/');char d[256]=".";if(sl){int n=sl-w;if(n>250)return;memcpy(d,w,n);d[n]=0;if(!n)strcpy(d,"/h0");}const char*pat=sl?sl+1:w;int at=c->n,f=I_Open(d,129);if(f>=0){static Dirent e[64];int r;while((r=I_Read(f,e,sizeof e))>0)for(int i=0;i<r/64;i++)if(e[i].fd&&e[i].name[0]!='.'&&match(pat,e[i].name)&&c->n<MAXW-1){char b[400];int n=snprintf(b,400,"%.*s%s",sl?(int)(sl-w+1):0,w,e[i].name);c->w[c->n++]=keep(b,n);}I_Close(f);}if(c->n==at)c->w[c->n++]=w;else qsort(c->w+at,c->n-at,sizeof(char*),cmp);}
static char*word(char**ps,int*q){char*s=*ps,b[4096];int n=0;*q=0;while(*s==' '||*s=='\t')s++;while(*s&&!strchr(" \t;&!|<>()\n",*s)&&n<4090){if(*s=='"'){*q=1;s++;while(*s&&*s!='"'&&n<4090)b[n++]=*s++;if(*s)s++;}else b[n++]=*s++;}*ps=s;return keep(b,n);}
static int run(char*s,int wait1);
static int waitfor(int pid){for(;;){int st,r=F_Wait(&st);if(r==-E_Signal)continue;if(r<0)return 0;if(r==pid)return st;for(int i=0;i<nbg;i++)if(bg[i]==r){bg[i]=bg[--nbg];if(inter)fprintf(stderr,"[%d] done%s%s\n",r,st?" - ":"",st?errmsg(st&255):"");break;}}}
static int redir(int fd,const char*n,int mode,int app){int f;if(mode==1)f=I_Open(n,1);else if(app){f=I_Open(n,2);if(f==-E_PNNF)f=I_Create(n,2,0x0b);else if(f>=0)I_Seek(f,0,2);}else f=I_Create(n,2,0x10b);if(f==-E_CEF)f=I_Open(n,2);if(f<0)return f;I_Close(fd);I_Dup(f);I_Close(f);return 0;}
static int number(const char*s){char*e;int v=strtol(s,&e,10);if((*e|32)=='m')v*=1024;return v;}
// ----- alias -----
static struct{char*n,*v;}al[64];static int nal,soft;
static char*part(const char*s,int n){char*r=malloc(n+1);memcpy(r,s,n);r[n]=0;return r;}
static int afind(const char*w){for(int i=0;i<nal;i++)if(!strcmp(al[i].n,w))return i;return-1;}
static int sep(int c){return!c||strchr(" \t\r\n;&!|<>()",c)!=0;}
static int isalias(const char*s){for(int i=0;i<5;i++)if(tolower(s[i])!="alias"[i])return 0;return sep(s[5]);}
// alias / alias 名前 / alias 名前=中身 / alias 名前='語 語' ...
static int aliascmd(char**ps,int quiet){char*s=*ps+5;int k=0,st=0;for(;;){while(*s==' '||*s=='\t')s++;if(sep(*s))break;k++;char*n=s;while(!sep(*s)&&*s!='=')s++;int nl=s-n;char nm[64];snprintf(nm,64,"%.*s",nl,n);if(*s!='='){int i=afind(nm);if(i>=0)printf("alias %s='%s'\n",al[i].n,al[i].v);else{st=1;if(!quiet)fprintf(stderr,"alias: %s はまだありません。作るには  alias %s='命令'\n",nm,nm);}continue;}
s++;char*v=s;int q=*s=='\''||*s=='"'?*s:0;if(q){v=++s;while(*s&&*s!=q)s++;if(!*s){st=1;if(!quiet)fprintf(stderr,"alias: 閉じる %c がありません。例: alias ll='dir -e'\n",q);break;}}else while(!sep(*s))s++;int vl=s-v;if(q)s++;if(!nl||nl>60||strchr(nm,'/')||strchr(nm,'"')||strchr(nm,'\'')){st=1;if(!quiet)fprintf(stderr,"alias: その名前は使えません: %s\n",nm);continue;}
int i=afind(nm);if(i<0){if(nal==64){st=1;if(!quiet)fputs("alias: 64 個までです。いらないものを unalias で消してください\n",stderr);break;}i=nal++;al[i].n=strdup(nm);}al[i].v=part(v,vl);}
if(!k){if(nal)for(int i=0;i<nal;i++)printf("alias %s='%s'\n",al[i].n,al[i].v);else puts("alias はまだありません。作るには  alias ll='dir -e'");}fflush(stdout);*ps=s;return st;}
// ( ) の中へ渡すための並び
static char*adefs(void){char*b=malloc(65536);int n=0;*b=0;for(int i=0;i<nal&&n<60000;i++)n+=snprintf(b+n,65536-n,"%s=%s\n",al[i].n,al[i].v);strcat(b," ");char*r=keep(b,strlen(b));free(b);return r;}
static void aload(char*s){while(*s&&*s!=' '&&nal<64){char*e=strchr(s,10),*q=strchr(s,'=');if(!e||!q||q>e)break;al[nal].n=part(s,q-s);al[nal++].v=part(q+1,e-q-1);s=e+1;}}
// ----- 前に打った行 ----- /h0/SYS/history に残し、端末を開くときに読み戻す
#define HIST "/h0/SYS/history"
static char hlast[4096];
static void histload(void){I_SetStt(0,SS_Hist,(int)"");int f=I_Open(HIST,1);if(f<0)return;Stat s;I_GetStt(f,SS_FD,&s);int n=s.size,cut=n>65536?n-32768:0;if(cut)I_Seek(f,cut,0);char*b=malloc(n-cut+2);n=0;for(int r;(r=I_Read(f,b+n,(int)s.size-cut-n))>0;)n+=r;I_Close(f);b[n]=0;char*p=b;if(cut){p=strchr(b,10);p=p?p+1:b;f=I_Create(HIST,2,0x10b);if(f>=0){I_Write(f,p,strlen(p));I_Close(f);}}for(char*e;(e=strchr(p,10));p=e+1){*e=0;if(*p){I_SetStt(0,SS_Hist,(int)p);snprintf(hlast,sizeof hlast,"%s",p);}}free(b);}
static void histadd(const char*l){const char*p=l;while(*p==' '||*p=='\t')p++;if(!*p||*l==' '||!strcmp(l,hlast))return;snprintf(hlast,sizeof hlast,"%s",l);int f=I_Open(HIST,2);if(f==-E_PNNF)f=I_Create(HIST,2,0x0b);if(f<0)return;char b[4100];int n=snprintf(b,sizeof b,"%s\n",l);I_Seek(f,0,2);I_Write(f,b,n);I_Close(f);}
// 名前のモジュールかファイルを走らせる。モジュールでなければ手続きファイルとして shell に渡す
static int start(Cmd*c){char*b=malloc(65536);int n=0;*b=0;for(int i=1;i<c->n&&n<65000;i++){int q=!c->w[i][0]||strchr(c->w[i],' ')!=0;for(char*p=c->w[i];*p;p++)if(*p=='"')*p=1;n+=snprintf(b+n,65536-n,q?"%s\"%s\"":"%s%s",i>1?" ":"",c->w[i]);}int r=F_Fork(c->w[0],b,n,c->mem);if(r==-E_MNF||r==-E_BMID||r==-E_BTyp){int f=I_Open(c->w[0],1);if(f<0)f=I_Open(c->w[0],5);if(f>=0){I_Close(f);char*d=malloc(65536);n=snprintf(d,65536,"-f %s %s",c->w[0],b);r=F_Fork("shell",d,n,0);free(d);}
// 名前.exe は、neo9 になければパソコンのプログラム (pc を省いた書き方)
else{int k=strlen(c->w[0]);if(k>4&&!strcasecmp(c->w[0]+k-4,".exe")){char*d=malloc(65536);n=snprintf(d,65536,strchr(c->w[0],' ')?"\"%s\" %s":"%s %s",c->w[0],b);r=F_Fork("pc",d,n,0);free(d);}}}free(b);return r;}
static int builtin(Cmd*c,int*st){char*w=c->w[0];*st=0;char*a=c->n>1?c->w[1]:0;
if(!strcasecmp(w,"chd")||!strcasecmp(w,"cd")||!strcasecmp(w,"chx")){int r=I_ChgDir(a?a:"/h0",tolower(w[2])=='x'?4:1);if(r<0)err(*st=-r);return 1;}
if(!strcasecmp(w,"ex")||!strcasecmp(w,"logout")||!strcasecmp(w,"exit")){if(!strcasecmp(w,"ex")&&a){char b[4096];int n=0;for(int i=2;i<c->n;i++)n+=snprintf(b+n,4096-n,"%s%s",i>2?" ":"",c->w[i]);err(*st=F_Chain(a,b,n,c->mem));return 1;}exit(a?atoi(a):0);}
if(!strcasecmp(w,"kill")){for(int i=1;i<c->n;i++){int r=F_Send(atoi(c->w[i]),S_Kill);if(r<0)err(*st=-r);}return 1;}
if(!strcasecmp(w,"setpr")&&c->n>2){int r=F_SPrior(atoi(a),atoi(c->w[2]));if(r<0)err(*st=-r);return 1;}
if(!strcasecmp(w,"w")||!strcasecmp(w,"wait")){while(nbg)waitfor(-1);return 1;}
if(w[0]=='-'&&w[1]){for(char*p=w+1;*p;p++)switch(*p){case't':echo=1;break;case'x':stop=1;break;}return 1;}
if(!strcasecmp(w,"unalias")){if(!a){fputs("unalias: 消す名前を書いてください (alias で一覧)\n",stderr);*st=1;}for(int i=1;i<c->n;i++){int k=afind(c->w[i]);if(k<0){fprintf(stderr,"unalias: %s はありません (alias で一覧)\n",c->w[i]);*st=1;}else al[k]=al[--nal];}return 1;}
if(!strcasecmp(w,"noecho")){echo=0;return 1;}if(!strcasecmp(w,"goon")){stop=0;return 1;}
if((w[0]|32)=='i'&&w[1]=='='){int f=I_Open(w+2,3);if(f<0){err(*st=-f);return 1;}for(int i=0;i<3;i++)I_Close(i);I_Dup(f);I_Dup(f);I_Dup(f);I_Close(f);return 1;}
return 0;}
// 次の ; && || & まで飛ばす
static char*skip(char*s){int d=0;for(;*s&&*s!=10;s++){if(*s=='"'){s++;while(*s&&*s!='"')s++;if(!*s)break;}else if(*s=='(')d++;else if(*s==')'){if(d)d--;}else if(!d){if(*s==';'||(*s=='&'||*s=='|')&&s[1]==*s)break;if(*s=='&'){s++;break;}}}return s;}
// 1 行を実行する。soft は、&& や || の途中の失敗で終わったとき 1 (手続きファイルは止まらない)
static int run(char*s,int top){int st=0,nx=0;static char*xb[32];(void)top;soft=0;for(int i=0;i<32;i++){free(xb[i]);xb[i]=0;}
while(*s){while(*s==' '||*s==';'||*s=='\t'||*s=='\r')s++;if(!*s)break;if(*s=='*'||*s=='#'&&s[1]=='!'){break;}
// パイプでつながったひとまとまり
st=soft=0;int intr=0;if(isalias(s)){st=aliascmd(&s,0);goto fin;}
{int pids[32],np=0,in=-1,e=0,amp=0;for(;;){pp=np?pp:0;static Cmd c;memset(&c,0,sizeof c);char*sub=0;u64 au=0;again:while(*s==' ')s++;
if(*s=='('){int d=0;char*b=s+1;for(;*s;s++){if(*s=='"'){s++;while(*s&&*s!='"')s++;if(!*s)break;}if(*s=='(')d++;if(*s==')'&&!--d)break;}sub=keep(b,s-b);if(*s)s++;}
for(;;){while(*s==' '||*s=='\t')s++;int q;if(*s=='<'){s++;c.in=word(&s,&q);}else if(*s=='>'){s++;if(*s=='>'){s++;c.er=word(&s,&q);}else{if(*s=='+')c.app=1,s++;else if(*s=='-')s++;c.out=word(&s,&q);}}else if(*s=='#'&&isdigit(s[1])){s++;char*w=word(&s,&q);c.mem=number(w);}else if(!*s||strchr(";&!|\n",*s))break;else if(*s=='('||*s==')'){s++;}else{char*w=word(&s,&q);int a;
// 命令の名前が alias なら、中身に置きかえて読み直す (同じ名前は 1 つの命令に 1 回だけ)
if(!c.n&&!q&&nx<32&&(a=afind(w))>=0&&!(au>>a&1)){au|=1ull<<a;char*b=malloc(strlen(al[a].v)+strlen(s)+1);strcpy(b,al[a].v);strcat(b,s);s=xb[nx++]=b;goto again;}
if(!q&&(strchr(w,'*')||strchr(w,'?'))&&c.n)glob(&c,w);else if(c.n<MAXW-1)c.w[c.n++]=w;}}
int pipe=*s=='!'||*s=='|'&&s[1]!='|';if(pipe)s++;if(*s=='&'&&s[1]!='&'&&!pipe){amp=1;s++;}
if(!c.n&&!sub){if(c.in||c.out||pipe){e=E_BPNam;}break;}
if(sub){int k=0;c.w[k++]="shell";if(nal){c.w[k++]="-A";c.w[k++]=adefs();}c.w[k++]="-c";c.w[k++]=sub;c.n=k;}
int b;if(!pipe&&in<0&&!np&&!c.in&&!c.out&&!c.er&&builtin(&c,&b)){st=b;break;}
int sv[3]={-1,-1,-1},rw[2]={-1,-1};for(int i=0;i<3;i++)sv[i]=I_Dup(i);
if(in>=0){I_Close(0);I_Dup(in);I_Close(in);in=-1;}if(pipe){I_Pipe(rw);I_Close(1);I_Dup(rw[1]);I_Close(rw[1]);in=rw[0];}
if(c.in)e=redir(0,c.in,1,0);if(!e&&c.out)e=redir(1,c.out,2,c.app);if(!e&&c.er)e=redir(2,c.er,2,0);
// パイプの読み口は子に渡らない (子が受け継ぐのは 0 1 2 だけ)
int r=e?e:start(&c);for(int i=0;i<3;i++){if(sv[i]<0)continue;I_Close(i);I_Dup(sv[i]);I_Close(sv[i]);}
if(r<0){fprintf(stderr,"%s: ",c.w[0]);e=r;if(pipe)s=skip(s);break;}if(!amp)I_SetStt(2,SS_Fg,r);pids[np++]=r;if(!pipe||np==32)break;}
if(in>=0)I_Close(in);if(e){err(e);st=e<0?-e:e;}
if(np&&amp){for(int i=0;i<np;i++)if(nbg<64)bg[nbg++]=pids[i];if(inter)fprintf(stderr,"[%d]\n",pids[np-1]);}
else for(int i=0;i<np;i++){int k=waitfor(pids[i]);if(i==np-1&&!e){st=k&255;if(k&0x200&&st!=228){fputs("\n",stderr);intr=1;}else if(!(k&0x100)&&!(*s=='|'&&s[1]=='|'))err(st);}}}
fin:while(*s==' '||*s=='\t')s++;if(*s==')')s++;while(*s==' ')s++;
{int go=0;while((*s=='&'||*s=='|')&&s[1]==*s){go=*s=='&'?!st:st&&!intr;s+=2;if(go)break;if(st)soft=1;s=skip(s);}if(go)continue;}
if(st&&stop&&!inter&&!soft)return st|0x100;}
return st&&soft?st|0x100:st;}
static void prompt(void){static Prdsc d;F_GPrDsc(F_ID(),&d);strcpy(cwd,d.cwds);printf("\x1b[0m\x1b[?25h\x1b[36mneo9\x1b[0m:%s\x1b[33m$\x1b[0m ",cwd);fflush(stdout);}
int main(int ac,char**av){static char l[4096];F_Icpt(onsig);
if(ac>2&&!strcmp(av[1],"-A")){aload(av[2]);av[2]=av[0];av+=2;ac-=2;}
if(ac>2&&!strcmp(av[1],"-c")){echo=0;return run(av[2],1);}
if(ac>1&&(!strcmp(av[1],"-l")||!strcmp(av[1],"-i"))){int boot=av[1][1]=='l';ac=1;int f=I_Open("/h0/SYS/motd",1);if(f>=0){int r;while((r=I_Read(f,l,4096))>0)I_Write(1,l,r);I_Close(f);}f=boot?I_Open("/h0/startup",1):-1;if(f>=0){I_Close(f);char b[]="shell /h0/startup";run(b,1);}
// startup の alias の行は、どの端末でも使えるように自分でも読む
FILE*q=fopen("/h0/startup","r");if(q){while(fgets(l,4000,q)){char*p=l;while(*p==' ')p++;if(isalias(p)&&strchr(p,'='))aliascmd(&p,1);}fclose(q);}histload();}
FILE*in=stdin;char*arg[10]={0};int na=0;
if(ac>1){int i=1;if(!strcmp(av[1],"-f"))i=2;if(i<ac&&av[i][0]!='-'){int f=I_Open(av[i],1);if(f<0)f=I_Open(av[i],5);if(f<0)die(f,av[i]);in=fdopen(f,"r");for(;i<ac&&na<10;i++)arg[na++]=av[i];}else{strcpy(l,"");for(;i<ac;i++){strcat(l,av[i]);strcat(l," ");}return run(l,1);}}
Opt o;inter=in==stdin&&I_GetStt(0,SS_Opt,&o)>=0&&o.type==3;
for(;;){if(inter){prompt();I_SetStt(0,SS_Opt,2);int r=I_ReadLn(0,l,4000);I_SetStt(0,SS_Opt,1);if(r==-E_Signal){fputs("\n",stderr);continue;}if(r==-E_EOF){Prdsc d;F_GPrDsc(F_ID(),&d);if(d.ppid)break;puts("");continue;}if(r<0)break;l[r]=0;if(r&&l[r-1]==10)l[r-1]=0;histadd(l);last=run(l,1);
// 終わった裏の仕事を知らせる
for(int i=0;i<nbg;i++){Prdsc d;if(F_GPrDsc(bg[i],&d)<0||d.state==3){waitfor(-2);break;}}}
else{char raw[4096];if(!fgets(raw,4000,in))break;int n=0;for(char*p=raw;*p&&*p!=10&&n<4000;p++)if(*p=='$'&&isdigit(p[1])){p++;if(*p-'0'<na)n+=snprintf(l+n,4000-n,"%s",arg[*p-'0']);}else l[n++]=*p;l[n]=0;if(echo)fprintf(stderr,"%s\n",l);last=run(l,1);if(last&&stop&&!soft)return last|0x100;}}
return 0;}
