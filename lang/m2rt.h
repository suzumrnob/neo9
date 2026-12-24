// Modula-2 の実行時の部品と、C で書いた標準の MODULE。名前は「MODULE 名_手続き名」。開いた配列は (番地, HIGH) の 2 つで渡る
#include <os9.h>
#define F static
static const char*const _m2nm[];
#ifdef M2SUB
extern void _m2es(int c,const char*m,int l);          // 主なプログラムの側にある
#else
#ifdef M2HOST
#define LF __attribute__((used,visibility("default")))
#else
#define LF static
#endif
F int _m2ac;F char**_m2av;
LF void InOut_Flush_(void);
F void _m2end(int c){InOut_Flush_();exit(c);}
LF __attribute__((noinline,cold)) void _m2es(int c,const char*m,int l){static const char*const T[]={"","index out of range","value out of range","no matching CASE label","function ended without RETURN","","divide by zero"},*const J[]={"","配列の範囲の外です。添字と配列の大きさを確かめてください","その型の範囲に入らない値です","CASE に、この値の行がありません\n    ELSE を足すと、残り全部を受けられます","値を返す手続きが、RETURN を通らずに終わりました","","0 で割りました。割る数が 0 にならないか確かめてください"};InOut_Flush_();fprintf(stderr,"\n*** %s in %s, line %d\n%s%s%s",T[c],m,l,*J[c]?"    ":"",J[c],*J[c]?"\n":"");exit(0x101);}
#endif
F __attribute__((noinline,cold)) void _m2e(int c,int l){_m2es(c,_m2nm[l/1000000],l%1000000);__builtin_unreachable();}
F inline int _ix(int i,int n,int l){if((u32)i>=(u32)n)_m2e(1,l);return i;}
F inline u32 _ixo(u32 i,u32 h,int l){if(i>h)_m2e(1,l);return i;}
F inline int _m2r(int v,int a,int b,int l){if(v<a||v>b)_m2e(2,l);return v;}
F inline int _m2z(int v,int l){if(!v)_m2e(6,l);return v;}
F inline long long _m2zl(long long v,int l){if(!v)_m2e(6,l);return v;}
F inline int _m2cap(int c){return c>='a'&&c<='z'?c-32:c;}
F inline u32 _m2sr(int a,int b){u32 v=0;if(a<0)a=0;for(;a<=b&&a<32;a++)v|=1u<<a;return v;}
F int _m2sc(const void*a,u32 n,const void*b,u32 m){const u8*p=a,*q=b;for(;;){int x=n?*p++:0,y=m?*q++:0;if(n)n--;if(m)m--;if(x!=y)return x<y?-1:1;if(!x)return 0;}}
#define _m2ps(s) s
#define _m2as memcpy
#define _m2ca(p,n) memcpy(__builtin_alloca(n),p,n)
#ifndef M2SUB
#define _m2halt() _m2end(0)
F void nmcpy(char*d,const char*s,u32 h,u32 m){u32 i=0;for(;i<=h&&i<m-1&&s[i];i++)d[i]=s[i];d[i]=0;}
F void toarr(char*s,u32 h,const char*p){u32 i=0;for(;i<=h&&*p;)s[i++]=*p++;if(i<=h)s[i]=0;}
// ===== InOut =====
LF u8 InOut_Done=1,InOut_termCH;F char ob[8192],ib[4100];F int on,ip,in,ifd,ofd=1,ieof,pk,otty=-1;
LF void InOut_Flush_(void){char*p=ob;while(on>0){int n=I_Write(ofd,p,on);if(n<=0)break;p+=n;on-=n;}on=0;}
F inline void oc(int c){if(on>=8190)InOut_Flush_();ob[on++]=c;}
LF int InOut_WriteLn(void){oc(10);if(otty<0){Opt o;otty=I_GetStt(1,SS_Opt,&o)>=0&&o.type==3;}if(otty)InOut_Flush_();return 0;}
LF int InOut_Write(u8 c){if(c==10||c==13)InOut_WriteLn();else oc(c);return 0;}
LF int InOut_WriteString(char*s,u32 h){for(u32 i=0;i<=h&&s[i];i++)if(s[i]==10)InOut_WriteLn();else oc(s[i]);return 0;}
F int num(u64 v,u32 n,int b,int neg){char t[70];u32 i=0;do t[i++]="0123456789ABCDEF"[v%b];while(v/=b);if(neg)t[i++]='-';while(n-->i&&n<1000)oc(' ');while(i)oc(t[--i]);return 0;}
LF int InOut_WriteInt(int x,u32 n){return num(x<0?-(long long)x:x,n,10,x<0);}LF int InOut_WriteCard(u32 x,u32 n){return num(x,n,10,0);}LF int InOut_WriteLong(long long x,u32 n){return num(x<0?-(u64)x:x,n,10,x<0);}LF int InOut_WriteOct(u32 x,u32 n){return num(x,n,8,0);}LF int InOut_WriteHex(u32 x,u32 n){return num(x,n,16,0);}
F int get(void){if(pk){int n=pk;pk=0;return n;}if(ip>=in){InOut_Flush_();int n=ieof?0:I_ReadLn(ifd,ib,4096);if(n==-E_Signal)exit(0x203);if(n<=0){ieof=1;InOut_Done=0;InOut_termCH=0;return 0;}in=n;ip=0;}return(u8)ib[ip++];}
LF int InOut_Read(u8*p){*p=get();InOut_termCH=*p;InOut_Done=!ieof||*p;return 0;}
F int skip(void){int c;while((c=get())==' '||c==10||c==13||c==9);return c;}
LF int InOut_ReadString(char*s,u32 h){InOut_Done=1;int c=skip();u32 i=0;for(;c>' ';c=get())if(i<=h)s[i++]=c;if(i<=h)s[i]=0;InOut_termCH=c;InOut_Done=i>0;return 0;}
LF int InOut_ReadLine(char*s,u32 h){int c;u32 i=0;InOut_Done=1;while((c=get())&&c!=10)if(i<=h)s[i++]=c;if(i<=h)s[i]=0;InOut_termCH=c;InOut_Done=c!=0;return 0;}
F long long rn(int sg){long long v=0;int m=0,d=0,c;InOut_Done=1;c=skip();if(sg&&c=='-')m=1,c=get();else if(c=='+')c=get();while(c>='0'&&c<='9')v=v*10+c-'0',d=1,c=get();InOut_termCH=c;if(c>' ')pk=c;InOut_Done=d;return m?-v:v;}
LF int InOut_ReadInt(int*p){long long v=rn(1);if(v!=(int)v)InOut_Done=0;if(InOut_Done)*p=v;return 0;}LF int InOut_ReadCard(u32*p){long long v=rn(0);if(v!=(u32)v)InOut_Done=0;if(InOut_Done)*p=v;return 0;}LF int InOut_ReadLong(long long*p){long long v=rn(1);if(InOut_Done)*p=v;return 0;}
F void ask(const char*q,char*e,u32 h,char*b){int d=0,i;while(*q)oc(*q++);InOut_Flush_();ip=in=0;InOut_ReadString(b,190);for(i=0;b[i];i++)if(b[i]=='.')d=1;if(i&&!d&&e[0]){if(e[0]!='.')b[i++]='.';nmcpy(b+i,e,h,40);}}
LF int InOut_CloseInput(void){if(ifd)I_Close(ifd);ifd=ip=in=ieof=pk=0;return 0;}LF int InOut_CloseOutput(void){InOut_Flush_();if(ofd!=1)I_Close(ofd);ofd=1;return 0;}
LF int InOut_OpenInput(char*e,u32 h){char b[240];InOut_CloseInput();ask("in> ",e,h,b);int f=I_Open(b,1);InOut_Done=f>=0;if(f>=0)ifd=f;return 0;}LF int InOut_OpenOutput(char*e,u32 h){char b[240];InOut_CloseOutput();ask("out> ",e,h,b);int f=I_Create(b,2,0x10b);InOut_Done=f>=0;if(f>=0)ofd=f;return 0;}
// ===== FileSystem =====
struct M2F{u8 res,eof;int path;long long pos;} __attribute__((packed));typedef struct M2F MF;F MF*bf;F char bb[16384];F int bn,bi,wr;
F void fsync_(void){if(bf){if(wr){if(bi&&I_Write(bf->path,bb,bi)!=bi)bf->res=1;}else if(bi<bn)I_Seek(bf->path,bf->pos,0);}bf=0;bn=bi=wr=0;}
F void fuse(MF*f,int w){if(bf!=f||wr!=w){fsync_();bf=f;wr=w;}}
F void fop(MF*f,int p){f->path=p;f->res=p<0;f->eof=0;f->pos=0;}
LF int FileSystem_Lookup(void*v,char*s,u32 h,u8 n){char b[300];nmcpy(b,s,h,300);int p=I_Open(b,3);if(p<0)p=I_Open(b,1);if(p<0&&n)p=I_Create(b,3,0x0b);fop(v,p);return 0;}
LF int FileSystem_Create(void*v,char*s,u32 h){char b[300];nmcpy(b,s,h,300);fop(v,I_Create(b,3,0x10b));return 0;}
LF int FileSystem_Close(void*v){MF*f=v;if(bf==f)fsync_();if(f->path>=0)f->res|=I_Close(f->path)<0;f->path=-1;return 0;}
LF int FileSystem_Delete(char*s,u32 h,u8*ok){char b[300];nmcpy(b,s,h,300);*ok=I_Delete(b,1)>=0;return 0;}
F inline int gc(MF*f){if(f->path<0){f->eof=1;f->res=1;return-1;}if(bf!=f||wr)fuse(f,0);if(bi>=bn){bn=I_Read(f->path,bb,sizeof bb);bi=0;if(bn<=0){bn=0;f->eof=1;return-1;}}f->pos++;return(u8)bb[bi++];}
F inline void pc(MF*f,int c){if(f->path<0){f->res=1;return;}if(bf!=f||!wr)fuse(f,1);bb[bi++]=c;f->pos++;if(bi==sizeof bb){if(I_Write(f->path,bb,bi)!=bi)f->res=1;bi=0;}}
LF int FileSystem_ReadChar(void*f,u8*p){int c=gc(f);*p=c<0?0:c;return 0;}LF int FileSystem_WriteChar(void*f,u8 c){pc(f,c);return 0;}
LF int FileSystem_ReadLine(void*f,char*s,u32 h){u32 i=0;int c;while((c=gc(f))>=0&&c!=10)if(i<=h)s[i++]=c;if(i<=h)s[i]=0;if(i)((MF*)f)->eof=0;return 0;}
LF int FileSystem_WriteString(void*f,char*s,u32 h){for(u32 i=0;i<=h&&s[i];i++)pc(f,s[i]);return 0;}LF int FileSystem_WriteLn(void*f){pc(f,10);return 0;}
LF int FileSystem_ReadBlock(void*f,char*p,u32 h){for(u32 i=0;i<=h;i++){int c=gc(f);if(c<0)return 0;*p++=c;}return 0;}LF int FileSystem_WriteBlock(void*f,char*p,u32 h){for(u32 i=0;i<=h;i++)pc(f,*p++);return 0;}
LF int FileSystem_ReadWord(void*f,u32*p){return FileSystem_ReadBlock(f,(char*)p,3);}LF int FileSystem_WriteWord(void*f,u32 w){return FileSystem_WriteBlock(f,(char*)&w,3);}
LF int FileSystem_SetPos(void*v,long long n){MF*f=v;if(bf==f)fsync_();f->pos=n;f->eof=0;f->res=I_Seek(f->path,n,0)<0;return 0;}LF int FileSystem_GetPos(void*f,long long*p){*p=((MF*)f)->pos;return 0;}LF int FileSystem_Length(void*v,long long*p){MF*f=v;if(bf==f&&wr)fsync_();Stat s={0};I_GetStt(f->path,SS_FD,&s);*p=s.size;return 0;}
// ===== OS9 =====
LF u32 OS9_ArgCount(void){return _m2ac;}LF int OS9_GetArg(u32 n,char*s,u32 h){toarr(s,h,n<(u32)_m2ac?_m2av[n]:"");return 0;}
F int fk(const char*n,const char*a){InOut_Flush_();int p=F_Fork(n,a,strlen(a),0);if(p>=0)I_SetStt(2,SS_Fg,p);return p;}
LF int OS9_Wait(int*id,int*st){int r;do r=F_Wait(st);while(r==-E_Signal);*id=r;*st&=255;return 0;}
LF int OS9_Shell(char*s,u32 h,int*st){char b[1000],c[1010];nmcpy(b,s,h,1000);for(char*p=b;*p;p++)if(*p=='"')*p=1;sprintf(c,"-c \"%s\"",b);int p=fk("shell",c),q;*st=-1;if(p>=0)do{OS9_Wait(&q,st);}while(q!=p&&q>=0);return 0;}
LF int OS9_Fork(char*n,u32 nh,char*a,u32 ah,int*id){char b[300],c[1000];nmcpy(b,n,nh,300);nmcpy(c,a,ah,1000);*id=fk(b,c);return 0;}
LF int OS9_Kill(int id,int s,u8*ok){*ok=F_Send(id,s)>=0;return 0;}LF int OS9_Sleep(u32 n){InOut_Flush_();F_Sleep(n*1000./60);return 0;}LF int OS9_ProcessId(void){return F_ID();}
LF int OS9_GetTime(u32*y,u32*m,u32*d,u32*h,u32*n,u32*s){Tm t;timeof(F_Time(),&t);*y=t.y;*m=t.mo;*d=t.d;*h=t.h;*n=t.mi;*s=t.s;return 0;}LF int OS9_ChangeDir(char*s,u32 h,u8*ok){char b[300];nmcpy(b,s,h,300);*ok=I_ChgDir(b,1)>=0;return 0;}
LF double OS9_Ticks(void){return F_Tick();}
// ===== Terminal =====
LF int Terminal_Read(u8*p){InOut_Flush_();int r=I_Read(0,p,1);if(r<=0)*p=0;if(*p==13)*p=10;return 0;}LF int Terminal_BusyRead(u8*p){*p=0;InOut_Flush_();if(I_GetStt(0,SS_Ready,0)>0)Terminal_Read(p);return 0;}
LF int Terminal_Write(u8 c){InOut_Write(c);return 0;}LF int Terminal_WriteLn(void){return InOut_WriteLn();}LF int Terminal_WriteString(char*s,u32 h){InOut_WriteString(s,h);InOut_Flush_();return 0;}
F void esc(const char*s){while(*s)oc(*s++);}LF int Terminal_ClearScreen(void){esc("\x1b[2J\x1b[H");InOut_Flush_();return 0;}LF int Terminal_GotoXY(u32 x,u32 y){char b[40];sprintf(b,"\x1b[%u;%uH",y+1,x+1);esc(b);return 0;}LF int Terminal_Color(u32 c){char b[8]="\x1b[90m";b[3]="04152637"[c&7];if(c>7||!c)c=7;esc(b);return 0;}
// ===== MathLib0 =====
LF double MathLib0_sqrt(double x){return sqrt(x);}LF double MathLib0_exp(double x){return exp(x);}LF double MathLib0_ln(double x){return log(x);}LF double MathLib0_sin(double x){return sin(x);}LF double MathLib0_cos(double x){return cos(x);}LF double MathLib0_arctan(double x){return atan(x);}LF double MathLib0_real(int n){return n;}LF int MathLib0_entier(double x){return(int)floor(x);}
LF int MathLib0_ToStr(double x,u32 d,u8 e,char*s,u32 h){char b[500];snprintf(b,500,e?"%.*E":"%.*f",d>300?300:d,x);toarr(s,h,b);return 0;}
LF int MathLib0_FromStr(char*s,u32 h,double*p,u8*ok){char b[80],*e;nmcpy(b,s,h,80);double v=strtod(b,&e);while(*e==' ')e++;*ok=e!=b&&!*e;if(*ok)*p=v;return 0;}
// ===== Storage =====
LF int Storage_ALLOCATE(char**a,u32 n){if(!(*a=malloc(n))){InOut_Flush_();fputs("*** out of memory\n",stderr);exit(0x101);}return 0;}LF int Storage_DEALLOCATE(char**a,u32 n){free(*a);*a=0;return 0;}LF u8 Storage_Available(u32 n){char*p=malloc(n);free(p);return p!=0;}
// ===== Loader ===== 名前でモジュールをつなぎ、手続きをさがす
F char lnm[64][40];
LF int Loader_Load(char*s,u32 h,int*m,u8*ok){char b[40];nmcpy(b,s,h,40);*ok=0;int k=F_Link(b);if(k<0)return 0;char f[60];for(int i=0;i<64;i++)if(!lnm[i][0]||!strcmp(lnm[i],b)){int first=!lnm[i][0];strcpy(lnm[i],b);*m=k*64+i;sprintf(f,"%s__init",b);int e=F_Entry(k,f);if(e<0)return 0;if(first)((int(*)(void))e)();*ok=1;return 0;}return 0;}
LF int Loader_Lookup(int m,char*s,u32 h,u32*p,u32 ph,u8*ok){char b[60],f[110];nmcpy(b,s,h,60);sprintf(f,"%s_%s",lnm[m&63],b);int e=F_Entry(m>>6,f);*ok=e>=0;if(*ok)*p=e;return 0;}
#endif

#ifndef M2SUB
//@GFX
#endif
