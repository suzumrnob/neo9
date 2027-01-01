// rlib: R を、ほかの言語から部品として使うためのもの。webR を持つ  pc webr -s  を横で始めて、パイプで話す (qtlib と同じ形)
//   r_begin("mean"); r_vec(v); r_send();   答えは r_len r_copy (文字)、r_count r_nums (数)
#include <os9.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int out=-1,in=-1,n,cap,an,acap,cnt,over,args,plots,bn,bp;
static char*req,*ans,b[65536];static double*num;
static const char INIT[]=".n9<-function(e){v<-tryCatch(withVisible(e),error=function(c)structure(list(conditionMessage(c)),class='n9err'));if(inherits(v,'n9err'))cat('\\002!',v[[1]],'\\n',sep='')else{s<-v$visible;v<-v$value;if(is.null(v)||!s)cat('\\002n\\n')else if((is.numeric(v)||is.logical(v))&&!is.object(v))cat('\\002d',paste(sprintf('%.17g',as.double(v)),collapse=' '),'\\n',sep='')else cat('\\002s',paste(if(is.character(v))v else capture.output(print(v)),collapse='\\n'),'\\n',sep='')};invisible()}\n";
static void add(const char*s,int k){if(n+k>cap)req=realloc(req,cap=(n+k)*2+256);memcpy(req+n,s,k);n+=k;}
static int all(const char*p,int k){while(k>0){int r=I_Write(out,(char*)p,k);if(r<=0)return 0;p+=r;k-=r;}return 1;}
static int ch(void){if(bp>=bn){bn=I_Read(in,b,sizeof b);bp=0;if(bn<=0){bn=0;over=1;return-1;}}return(unsigned char)b[bp++];}
static void keep(int c){if(an+1>=acap)ans=realloc(ans,acap=acap*2+256);ans[an++]=c;ans[an]=0;}
static void show(int k){char f[32],p[40];snprintf(f,sizeof f,"/h0/rplot%d_%d.png",F_ID(),++plots);FILE*o=fopen(f,"wb");int c;while(k-->0&&(c=ch())>=0)if(o)fputc(c,o);if(!o)return;fclose(o);int s1=I_Dup(1);I_Close(1);I_Dup(2);F_Fork("rview",p,snprintf(p,sizeof p,"-d %s",f),0);I_Close(1);I_Dup(s1);I_Close(s1);}   // 窓が、呼んだ側のパイプを握ったままにしないように
// 答えを \x04 の行まで読む。種類: d 数 s 文字 n なし ! まちがい 0 R が終わっていた
static int get(void){int k=0;an=cnt=0;keep(0);an=0;for(;;){int c=ch(),s=an;if(c<0)return 0;
    if(c==4){ch();break;}
    if(c==5){char h[32];int i=0;while((c=ch())>=0&&c!='\n')if(i<31)h[i++]=c;h[i]=0;show(atoi(h+4));continue;}
    if(c==2){k=ch();an=s=0;c=ch();}
    while(c>=0&&c!='\n'){keep(c);c=ch();}keep('\n');}
    while(an&&ans[an-1]=='\n')ans[--an]=0;
    if(k=='d'){int m=1;for(int i=0;i<an;i++)m+=ans[i]==' ';num=realloc(num,m*sizeof*num);char*p=ans,*e;while(*p){num[cnt]=strtod(p,&e);if(e==p){num[cnt]=__builtin_nan("");while(*e&&*e!=' ')e++;}cnt++;p=e;while(*p==' ')p++;}}
    return k?k:'!';}
EXPORT("r_open") int r_open(void){int a[2],c[2],r,s0,s1;if(out>=0)return 0;if((r=I_Pipe(a))<0)return r;if((r=I_Pipe(c))<0)return r;fflush(stdout);
    s0=I_Dup(0);I_Close(0);I_Dup(a[0]);s1=I_Dup(1);I_Close(1);I_Dup(c[1]);char p[32];r=F_Fork("pc",p,snprintf(p,sizeof p,"webr -s %d",F_ID()),0);   // 番号は、呼んだ側が終わったことを知るため
    I_Close(0);I_Dup(s0);I_Close(s0);I_Close(1);I_Dup(s1);I_Close(s1);I_Close(a[0]);I_Close(c[1]);if(r<0){I_Close(a[1]);I_Close(c[0]);return r;}
    out=a[1];in=c[0];if(!all(INIT,sizeof INIT-1))return-245;get();return over?-245:0;}
static void comma(void){if(args++)add(",",1);}
static void quote(const char*s,int k){add("\"",1);for(int i=0;i<k;i++)if(s[i]=='\n')add("\\n",2);else{if(s[i]=='"'||s[i]=='\\')add("\\",1);add(s+i,1);}add("\"",1);}
static int nm;static void sep(void){if(nm)nm=0;else comma();}
EXPORT("r_begin") void r_begin(const char*f,int k){n=args=nm=0;add(".n9(",4);add(f,k);add("(",1);}
EXPORT("r_name") void r_name(const char*s,int k){comma();add(s,k);add("=",1);nm=1;}
EXPORT("r_str") void r_str(const char*s,int k){sep();quote(s,k);}
EXPORT("r_raw") void r_raw(const char*s,int k){sep();add(s,k);}
static void d1(double v){char t[40];if(v!=v)add("NaN",3);else if(v>1.7976931348623157e308)add("Inf",3);else if(v<-1.7976931348623157e308)add("-Inf",4);else add(t,snprintf(t,sizeof t,"%.17g",v));}
EXPORT("r_num") void r_num(double v){sep();d1(v);}
EXPORT("r_vec") void r_vec(const double*v,int k){sep();add("c(",2);for(int i=0;i<k;i++){if(i)add(",",1);d1(v[i]);}add(")",1);}
static int go(void){if(out<0||over||!all(req,n))return 0;return get();}
EXPORT("r_send") int r_send(void){add("))\n",3);return go();}
// R の式をそのまま
EXPORT("r_eval") int r_eval(const char*s,int k){n=0;add(".n9(eval(parse(text=",20);quote(s,k);add("),globalenv()))\n",16);return go();}
EXPORT("r_len") int r_len(void){return an;}
EXPORT("r_copy") void r_copy(char*p,int k){memcpy(p,ans,k<an?k:an);}
EXPORT("r_count") int r_count(void){return cnt;}
EXPORT("r_nums") void r_nums(double*p,int k){memcpy(p,num,(k<cnt?k:cnt)*sizeof*p);}
// ----- 3 次元のグラフ。窓は r3view が出す。描くだけなら R は動かさない -----
//   r3_begin(題); r3_labels(x, y, z); r3_points(x, y, z, 色); r3_surface(x, y, z); r3_show();   重ねてよい
//   面の z は、x が先に進む順 (z[i + nx*j])。色は 0xRRGGBB、-1 なら高さの色
static char*g;static int gn,gc,gp;static double*P[3];
static void put(const void*p,int k){if(gn+k>gc)g=realloc(g,gc=(gn+k)*2+256);memcpy(g+gn,p,k);gn+=k;}
static void fix(const char*s,int k,int w){char t[80]={0};if(k>w-1){k=w-1;while(k>0&&(s[k]&0xc0)==0x80)k--;}memcpy(t,s,k);put(t,w);}
EXPORT("r3_begin") void r3_begin(const char*s,int k){gn=gp=0;put("R3D1",4);fix(s,k,80);fix("x",1,40);fix("y",1,40);fix("z",1,40);}
EXPORT("r3_labels") void r3_labels(const char*a,int i,const char*b,int j,const char*c,int k){int e=gn;if(e<204)return;gn=84;fix(a,i,40);fix(b,j,40);fix(c,k,40);gn=e;}
static void head(int k,int c,int x,int y){int h[4]={k,c,x,y};put(h,16);}
EXPORT("r3_points") int r3_points(const double*x,int nx,const double*y,int ny,const double*z,int nz,int color){if(gn<204||nx!=ny||nx!=nz)return-1;head(2,color,nx,0);put(x,nx*8);put(y,nx*8);put(z,nx*8);const double*v[3]={x,y,z};for(int i=0;i<3;i++){P[i]=realloc(P[i],nx*8+8);memcpy(P[i],v[i],nx*8);}gp=nx;return 0;}
EXPORT("r3_surface") int r3_surface(const double*x,int nx,const double*y,int ny,const double*z,int nz){if(gn<204||nx<2||ny<2||nz!=nx*ny)return-1;head(1,-1,nx,ny);put(x,nx*8);put(y,ny*8);put(z,nz*8);return 0;}
// R の行列をそのまま面にする ("volcano" など)。戻り値は r_send と同じ
EXPORT("r3_matrix") int r3_matrix(const char*s,int k){int r=r_open();if(r<0)return 0;static const char A[]="(function(z){z<-as.matrix(z);c(dim(z),seq_len(nrow(z)),seq_len(ncol(z)),z)})";r_begin(A,sizeof A-1);r_raw(s,k);r=r_send();if(r!='d'||cnt<6)return r=='!'||!r?r:'!';int nx=num[0],ny=num[1];return r3_surface(num+2,nx,num+2+nx,ny,num+2+nx+ny,nx*ny)<0?'!':'d';}
// 直前の点に合う面を R で求めて重ねる。how は "lm" (平らな面) か "loess" (なめらかな面)。あてはまりの良さ (1 が最高) は r_nums で
EXPORT("r3_fit") int r3_fit(const char*s,int k){int r=r_open();if(r<0||!gp)return 0;static const char A[]="(function(x,y,z,f){m<-if(f=='loess')loess(z~x*y)else lm(z~x+y);a<-seq(min(x),max(x),length.out=30);b<-seq(min(y),max(y),length.out=30);c(1-sum(residuals(m)^2)/sum((z-mean(z))^2),a,b,as.vector(predict(m,expand.grid(x=a,y=b))))})";r_begin(A,sizeof A-1);for(int i=0;i<3;i++)r_vec(P[i],gp);r_str(s,k);r=r_send();if(r!='d'||cnt!=961)return r=='!'||!r?r:'!';r3_surface(num+1,30,num+31,30,num+61,900);return'd';}
EXPORT("r3_show") int r3_show(void){if(gn<=204)return-1;char f[32],p[40];snprintf(f,sizeof f,"/h0/r3d%d_%d.bin",F_ID(),++plots);FILE*o=fopen(f,"wb");if(!o)return-1;fwrite(g,1,gn,o);fclose(o);int s1=I_Dup(1);I_Close(1);I_Dup(2);int r=F_Fork("r3view",p,snprintf(p,sizeof p,"-d %s",f),0);I_Close(1);I_Dup(s1);I_Close(s1);gn=0;return r<0?r:0;}
