// neo9 の C ライブラリー
#include "os9.h"
// ----- 文字列 -----
void*memcpy(void*d,const void*s,size_t n){__builtin_memmove(d,s,n);return d;}
void*memmove(void*d,const void*s,size_t n){__builtin_memmove(d,s,n);return d;}
void*memset(void*d,int c,size_t n){__builtin_memset(d,c,n);return d;}
int memcmp(const void*a,const void*b,size_t n){const u8*p=a,*q=b;for(;n--;p++,q++)if(*p!=*q)return*p-*q;return 0;}
size_t strlen(const char*s){const char*p=s;while(*p)p++;return p-s;}
char*strcpy(char*d,const char*s){char*r=d;while((*d++=*s++));return r;}
char*strncpy(char*d,const char*s,size_t n){size_t i=0;for(;i<n&&s[i];i++)d[i]=s[i];for(;i<n;i++)d[i]=0;return d;}
char*strcat(char*d,const char*s){strcpy(d+strlen(d),s);return d;}
char*strchr(const char*s,int c){for(;;s++){if(*s==(char)c)return(char*)s;if(!*s)return 0;}}
char*strrchr(const char*s,int c){const char*r=0;for(;;s++){if(*s==(char)c)r=s;if(!*s)return(char*)r;}}
char*strstr(const char*h,const char*n){size_t l=strlen(n);for(;*h||!l;h++){if(!strncmp(h,n,l))return(char*)h;if(!*h)break;}return 0;}
char*strdup(const char*s){char*p=malloc(strlen(s)+1);return p?strcpy(p,s):0;}
int strcmp(const char*a,const char*b){while(*a&&*a==*b)a++,b++;return(u8)*a-(u8)*b;}
int strncmp(const char*a,const char*b,size_t n){while(n&&*a&&*a==*b)a++,b++,n--;return n?(u8)*a-(u8)*b:0;}
int strcasecmp(const char*a,const char*b){while(*a&&tolower(*a)==tolower(*b))a++,b++;return tolower(*a)-tolower(*b);}
int isspace(int c){return c==32||c>=9&&c<=13;}int isdigit(int c){return c>='0'&&c<='9';}int isalpha(int c){return(c|32)>='a'&&(c|32)<='z';}int isalnum(int c){return isdigit(c)||isalpha(c);}int isprint(int c){return c>=32&&c<127;}
int toupper(int c){return c>='a'&&c<='z'?c-32:c;}int tolower(int c){return c>='A'&&c<='Z'?c+32:c;}
int abs(int a){return a<0?-a:a;}double sqrt(double x){return __builtin_sqrt(x);}double floor(double x){return __builtin_floor(x);}double ceil(double x){return __builtin_ceil(x);}double fabs(double x){return __builtin_fabs(x);}double fmod(double a,double b){return a-__builtin_trunc(a/b)*b;}
static u32 rs=2463534242u;void srand(unsigned s){rs=s?s:1;}int rand(void){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return rs&0x7fffffff;}
int atoi(const char*s){return strtol(s,0,10);}
long strtol(const char*s,char**e,int b){while(isspace(*s))s++;int n=0;if(*s=='-'||*s=='+')n=*s++=='-';if((b==0||b==16)&&*s=='$')s++,b=16;else if((b==0||b==16)&&s[0]=='0'&&(s[1]|32)=='x')s+=2,b=16;else if(!b)b=10;u32 v=0;for(;;s++){int d=isdigit(*s)?*s-48:isalpha(*s)?(*s|32)-87:99;if(d>=b)break;v=v*b+d;}if(e)*e=(char*)s;return n?-(long)v:(long)v;}
static double p10(int e){double r=1,b=10;int n=e<0?-e:e;for(;n;n>>=1,b*=b)if(n&1)r*=b;return e<0?1/r:r;}
double strtod(const char*s,char**e){while(isspace(*s))s++;int n=0,x=0,any=0;if(*s=='-'||*s=='+')n=*s++=='-';double v=0;for(;isdigit(*s);s++,any=1)v=v*10+*s-48;if(*s=='.')for(s++;isdigit(*s);s++,any=1)v=v*10+*s-48,x--;if(any&&(*s|32)=='e'){const char*q=s+1;int m=0,k=0;if(*q=='-'||*q=='+')m=*q++=='-';if(isdigit(*q)){while(isdigit(*q))k=k*10+*q++-48;x+=m?-k:k;s=q;}}if(e)*e=(char*)s;v=x<0?v/p10(-x):v*p10(x);return n?-v:v;}
double atof(const char*s){return strtod(s,0);}
// ----- メモリー ----- 大きさごとの空き一覧と、続きの場所。足りなければ memory.grow
typedef struct B{u32 sz;struct B*nx;}B;static B*bins[32];static u32 brk,top;extern u8 __heap_base;
static int binof(u32 n){return n<=16?4:32-__builtin_clz(n-1);}
void*malloc(size_t n){if(n>0x7ffffff0)return 0;int b=binof(n+8);u32 z=b<17?1u<<b:n+8+4095&~4095u;if(b<17){if(bins[b]){B*p=bins[b];bins[b]=p->nx;return(u8*)p+8;}}else{for(B**q=&bins[b];*q;q=&(*q)->nx)if((*q)->sz>=z){B*p=*q;*q=p->nx;return(u8*)p+8;}}
if(!top){brk=(u32)&__heap_base+15&~15;top=__builtin_wasm_memory_size(0)<<16;}if(brk+z>top||brk+z<brk){u32 pg=z+65535>>16;if(pg<16&&__builtin_wasm_memory_size(0)>64)pg=16;long o=__builtin_wasm_memory_grow(0,pg);if(o<0)return 0;if((u32)o<<16!=top)brk=(u32)o<<16;top=((u32)o<<16)+(pg<<16);}B*p=(B*)brk;brk+=z;p->sz=z;return(u8*)p+8;}
void free(void*v){if(!v)return;B*p=(B*)((u8*)v-8);int b=binof(p->sz);p->nx=bins[b];bins[b]=p;}
void*calloc(size_t a,size_t b){void*p=malloc(a*b);if(p)memset(p,0,a*b);return p;}
void*realloc(void*v,size_t n){if(!v)return malloc(n);u32 z=((B*)((u8*)v-8))->sz-8;if(z>=n)return v;void*p=malloc(n+n/2);if(!p)p=malloc(n);if(p){memcpy(p,v,z);free(v);}return p;}
static void sw(u8*a,u8*b,size_t z){while(z--){u8 t=*a;*a++=*b;*b++=t;}}
void qsort(void*v,size_t n,size_t z,int(*f)(const void*,const void*)){u8*a=v;while(n>1){sw(a,a+n/2*z,z);size_t i=0,j=n;for(;;){do i++;while(i<n&&f(a+i*z,a)<0);do j--;while(j&&f(a+j*z,a)>0);if(i>=j)break;sw(a+i*z,a+j*z,z);}sw(a,a+j*z,z);if(j<n-j-1){qsort(a,j,z,f);a+=(j+1)*z;n-=j+1;}else{qsort(a+(j+1)*z,n-j-1,z,f);n=j;}}}
// ----- 入出力 -----
struct FILE{int fd,mode,eof,un,tty;u8*buf;u32 n,pos,cap;struct FILE*nx;};
static u8 b0[4096],b1[4096];static FILE f0={0,1,0,-1,-1,b0,0,0,4096,0},f1={1,2,0,-1,-1,b1,0,0,4096,0},f2={2,2,0,-1,2,0,0,0,0,0};static FILE*files;
FILE*stdin=&f0,*stdout=&f1,*stderr=&f2;
static int tty(FILE*f){if(f->tty<0){Opt o;f->tty=I_GetStt(f->fd,SS_Opt,&o)>=0&&o.type==3;}return f->tty;}
static int wr(int fd,const u8*p,u32 n){while(n){int r=I_Write(fd,p,n);if(r<=0)return-1;p+=r;n-=r;}return 0;}
int fflush(FILE*f){if(!f){fflush(stdout);for(f=files;f;f=f->nx)fflush(f);return 0;}int r=0;if(f->mode==2&&f->n){r=wr(f->fd,f->buf,f->n);f->n=0;}return r;}
int fputc(int c,FILE*f){u8 ch=c;if(!f->cap){wr(f->fd,&ch,1);return ch;}f->buf[f->n++]=ch;if(f->n==f->cap||ch==10&&tty(f))if(fflush(f)<0)return EOF;return ch;}
size_t fwrite(const void*p,size_t z,size_t n,FILE*f){const u8*s=p;u32 m=z*n;if(!f->cap||m>=f->cap){fflush(f);return wr(f->fd,s,m)<0?0:n;}if(f->n+m>f->cap)fflush(f);memcpy(f->buf+f->n,s,m);f->n+=m;if(tty(f))for(u32 i=0;i<m;i++)if(s[i]==10){fflush(f);break;}return n;}
int fputs(const char*s,FILE*f){return fwrite(s,1,strlen(s),f)||!*s?0:EOF;}int puts(const char*s){fputs(s,stdout);return fputc(10,stdout);}int putchar(int c){return fputc(c,stdout);}
int fgetc(FILE*f){if(f->un>=0){int c=f->un;f->un=-1;return c;}if(f->pos==f->n){if(f->eof)return EOF;if(f==stdin)fflush(stdout);int r=tty(f)?I_ReadLn(f->fd,f->buf,f->cap):I_Read(f->fd,f->buf,f->cap);if(r<=0){f->eof=1;return EOF;}f->n=r;f->pos=0;}return f->buf[f->pos++];}
int ungetc(int c,FILE*f){f->un=c;return c;}int getchar(void){return fgetc(stdin);}int feof(FILE*f){return f->eof;}int fileno(FILE*f){return f->fd;}
char*fgets(char*s,int n,FILE*f){int i=0;while(i<n-1){int c=fgetc(f);if(c<0)break;s[i++]=c;if(c==10)break;}s[i]=0;return i?s:0;}
size_t fread(void*p,size_t z,size_t n,FILE*f){u8*d=p;size_t m=z*n,i=0;while(i<m){if(f->un<0&&f->pos<f->n){u32 k=f->n-f->pos;if(k>m-i)k=m-i;memcpy(d+i,f->buf+f->pos,k);f->pos+=k;i+=k;continue;}int c=fgetc(f);if(c<0)break;d[i++]=c;}return i/z;}
FILE*fdopen(int fd,const char*m){FILE*f=calloc(1,sizeof(FILE));f->fd=fd;f->mode=*m=='r'?1:2;f->un=-1;f->tty=-1;f->cap=16384;f->buf=malloc(f->cap);f->nx=files;files=f;return f;}
FILE*fopen(const char*n,const char*m){int fd=*m=='r'?I_Open(n,1):*m=='w'?I_Create(n,2,0x100|0x0b):I_Open(n,2);if(fd==-E_PNNF&&*m=='a')fd=I_Create(n,2,0x0b);if(fd<0)return 0;if(*m=='a')I_Seek(fd,0,2);return fdopen(fd,m);}
int fclose(FILE*f){int r=fflush(f);I_Close(f->fd);for(FILE**q=&files;*q;q=&(*q)->nx)if(*q==f){*q=f->nx;free(f->buf);free(f);break;}return r;}
void exit(int s){fflush(0);F_Exit(s);}
// ----- printf -----
typedef struct{char*b;size_t n,max;FILE*f;}Out;static void oc(Out*o,char c){if(o->f)fputc(c,o->f);else if(o->n<o->max)o->b[o->n]=c;o->n++;}
static void pad(Out*o,int n,char c){while(n-->0)oc(o,c);}
static int ftoa(char*b,double v,int p,char c){char*s=b;if(v!=v){strcpy(b,"nan");return 3;}if(v>1.7e308){strcpy(b,"inf");return 3;}if(p<0)p=6;int g=(c|32)=='g',al=0;if(g&&!p)p=1;int x=0;if((c|32)!='f'&&v>0){x=(int)floor(log10(v));double t=v/p10(x);if(t>=10)x++;if(t<1)x--;}
if(g){double r=.5*p10(x-p+1);int y=x;if(v+r>=p10(x+1))y++;if(y>=-4&&y<p){c='f';p=p-1-y;al=1;x=0;}else{c=c=='g'?'e':'E';p--;al=1;}}int ex=x;if((c|32)=='e'&&v>0){v/=p10(x);if(v+.5*p10(-p)>=10){v/=10;ex++;}}
int q=p>17?17:p;double m=p10(q);double ip=__builtin_trunc(v),fr=v-ip;if(v<1e15){fr=__builtin_nearbyint(fr*m);if(fr>=m){fr-=m;ip+=1;}}else fr=0;char t[340];int k=0;if(ip<1.8e19){u64 u=(u64)ip;do t[k++]=48+u%10;while(u/=10);}else{while(ip>=1&&k<330){double d=__builtin_trunc(ip/10);t[k++]=48+(int)(ip-d*10);ip=d;}}while(k)*s++=t[--k];if(p>0){*s++='.';u64 u=(u64)fr;char z[20];for(int i=q;i--;u/=10)z[i]=48+u%10;for(int i=0;i<q;i++)*s++=z[i];while(q++<p)*s++='0';if(al){while(s[-1]=='0')s--;if(s[-1]=='.')s--;}}
if((c|32)=='e'){*s++=c;*s++=ex<0?'-':'+';ex=abs(ex);if(ex>99)*s++=48+ex/100;*s++=48+ex/10%10;*s++=48+ex%10;}return s-b;}
static void fmt(Out*o,const char*f,va_list a){for(;*f;f++){if(*f!='%'){oc(o,*f);continue;}f++;int l=0,z=0,pl=0,sp=0,al=0,w=0,p=-1,L=0;for(;;f++){if(*f=='-')l=1;else if(*f=='0')z=1;else if(*f=='+')pl=1;else if(*f==' ')sp=1;else if(*f=='#')al=1;else break;}if(*f=='*'){w=va_arg(a,int);if(w<0)l=1,w=-w;f++;}else while(isdigit(*f))w=w*10+*f++-48;if(*f=='.'){f++;p=0;if(*f=='*')p=va_arg(a,int),f++;else while(isdigit(*f))p=p*10+*f++-48;}while(*f=='l'||*f=='h'||*f=='z')L+=*f++=='l';
char b[400],*s=b;int n=0;const char*pre="";switch(*f){case'd':case'i':case'u':case'x':case'X':case'o':case'p':{u64 v;if(*f=='d'||*f=='i'){long long x=L>1?va_arg(a,long long):va_arg(a,int);if(x<0)pre="-",v=-(u64)x;else v=x,pre=pl?"+":sp?" ":"";}else v=L>1?va_arg(a,u64):va_arg(a,u32);u32 bs=*f=='x'||*f=='X'||*f=='p'?16:*f=='o'?8:10;if(al&&bs==16)pre="0x";char t[70];const char*D=*f=='X'?"0123456789ABCDEF":"0123456789abcdef";do t[n++]=D[v%bs];while(v/=bs);while(n<p)t[n++]='0';for(int i=0;i<n;i++)b[i]=t[n-1-i];if(p>=0)z=0;break;}
case'c':b[0]=va_arg(a,int);n=1;z=0;break;case's':s=va_arg(a,char*);if(!s)s="(null)";while((p<0||n<p)&&s[n])n++;z=0;break;case'f':case'F':case'e':case'E':case'g':case'G':{double v=va_arg(a,double);if(v<0||1/v<0)pre="-",v=-v;else pre=pl?"+":sp?" ":"";n=ftoa(b,v,p>300?300:p,*f);if(v!=v||v>1.7e308)z=0;break;}case'%':oc(o,'%');continue;case 0:return;default:oc(o,'%');oc(o,*f);continue;}
int t=w-n-strlen(pre);if(!l&&!z)pad(o,t,' ');while(*pre)oc(o,*pre++);if(!l&&z)pad(o,t,'0');for(int i=0;i<n;i++)oc(o,s[i]);if(l)pad(o,t,' ');}}
int vfprintf(FILE*f,const char*s,va_list a){if(f==stderr){char b[1024];Out o={b,0,1024,0};fmt(&o,s,a);wr(2,(u8*)b,o.n<1024?o.n:1024);return o.n;}Out o={0,0,0,f};fmt(&o,s,a);return o.n;}
int vsnprintf(char*b,size_t n,const char*s,va_list a){Out o={b,0,n?n-1:0,0};fmt(&o,s,a);if(n)b[o.n<n-1?o.n:n-1]=0;return o.n;}
#define V(e) va_list a;va_start(a,f);int r=e;va_end(a);return r
int printf(const char*f,...){V(vfprintf(stdout,f,a));}int fprintf(FILE*o,const char*f,...){V(vfprintf(o,f,a));}int sprintf(char*b,const char*f,...){V(vsnprintf(b,0x7fffffff,f,a));}int snprintf(char*b,size_t n,const char*f,...){V(vsnprintf(b,n,f,a));}
// ----- 小道具 -----
const char*errmsg(int e){static const struct{short n;const char*s;}T[]={{102,"Memory Fault"},{103,"Bad Function Call"},{104,"Illegal Instruction"},{105,"Divide by Zero"},{106,"Stack Overflow"},{2,"Keyboard Abort"},{3,"Keyboard Interrupt"},{200,"Path Table Full"},{201,"Bad Path Number"},{203,"Bad Mode"},{205,"Bad Module ID"},{207,"Memory Full"},{208,"Unknown Service Request"},{211,"End Of File"},{214,"No Permission"},{215,"Bad Path Name"},{216,"Path Name Not Found"},{218,"File Already Exists"},{221,"Module Not Found"},{224,"Illegal Process ID"},{226,"No Children"},{228,"Process Aborted"},{229,"Process Table Full"},{232,"Module Bad CRC"},{245,"Write Error"},{248,"Media Full"},{249,"Wrong Type"},{255,"Signal"}};for(u32 i=0;i<sizeof T/sizeof*T;i++)if(T[i].n==e)return T[i].s;return"Unknown Error";}
void die(int e,const char*w){fflush(0);if(e<0)e=-e;if(w)fprintf(stderr,"%s: ",w);fprintf(stderr,"ERROR #%d - %s\n",e,errmsg(e));F_Exit(e|0x100);}
void timeof(double ms,Tm*t){long long s=(long long)floor(ms/1000)+F_TZ()*60;long long d=s/86400;int r=s%86400;if(r<0)r+=86400,d--;t->h=r/3600;t->mi=r/60%60;t->s=r%60;t->wd=(int)((d%7+11)%7);d+=719468;long long era=d/146097;u32 doe=d-era*146097,yoe=(doe-doe/1460+doe/36524-doe/146096)/365,doy=doe-(365*yoe+yoe/4-yoe/100),mp=(5*doy+2)/153;t->d=doy-(153*mp+2)/5+1;t->mo=mp<10?mp+3:mp-9;t->y=yoe+era*400+(t->mo<=2);}
int dwidth(const char*s){int w=0;for(const u8*p=(u8*)s;*p;){u32 c=*p++;if(c>=0xf0)c=(c&7)<<18|(p[0]&63)<<12|(p[1]&63)<<6|p[2]&63,p+=3;else if(c>=0xe0)c=(c&15)<<12|(p[0]&63)<<6|p[1]&63,p+=2;else if(c>=0xc0)p++;w+=c>=0x1100&&(c<0x1160||c>=0x2e80&&c<0xa4d0||c>=0xac00&&c<0xd7a4||c>=0xf900&&c<0xfb00||c>=0xff00&&c<0xff61||c>=0xffe0&&c<0xffe7||c>=0x1f300)?2:1;}return w;}
// ----- 始まり ----- 引数を空白で分ける ("..." はひとまとまり、番号 1 の文字は " の代わり)
EXPORT("_start") void _start(void){int n=F_Parm(0,0);char*b=malloc(n+1);F_Parm(b,n);b[n]=0;while(n&&(b[n-1]==10||b[n-1]==13))b[--n]=0;char**v=malloc((n/2+3)*sizeof*v);static char nm[32];Prdsc*d=malloc(sizeof*d);F_GPrDsc(F_ID(),d);strcpy(nm,d->name);free(d);int c=0;v[c++]=nm;char*s=b,*o;for(;;){while(*s==' ')s++;if(!*s)break;v[c++]=o=s;int q=0;while(*s&&(q||*s!=' ')){if(*s=='"'){q=!q;s++;}else{*o++=*s==1?'"':*s;s++;}}if(*s)s++;*o=0;}v[c]=0;exit(main(c,v));}
