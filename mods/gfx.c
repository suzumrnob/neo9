// gfx: 窓と 2D の絵の副プログラム。使い方は DEFS/gfx.h
// 絵はプロセスのメモリーの中に直接描く。画面のスレッドは、出来上がった 1 枚を写すだけ (線 1 本ごとの連絡はしない)
#define GFX_IMPL
#include "gfx.h"
#include <wasm_simd128.h>
#define API(r,n,a) EXPORT(#n) r g_##n a
static void fail(int e){if(e<0)e=-e;char m[]="gfx: ERROR #000\n";m[12]+=e/100;m[13]+=e/10%10;m[14]+=e%10;I_Write(2,m,16);F_Exit(e|0x100);}
#define die(e,w) fail(e)
SYS("F$Win") int F_Win(void*ctl);SYS("F$WinCtl") int F_WinCtl(void*,int op,int a);SYS("F$Glyph") int F_Glyph(int cp,double size,int style,void*out,int max);
SYS("F$Decode") int F_Decode(const void*data,int n,int*wh);SYS("F$Decoded") int F_Decoded(void*out);
typedef float f32;
// ----- 画面のスレッドと分け合う場所 (win.js と同じ並び) -----
static struct{
  int ver,w,h,mode;                // mode: 0 描いたそばから出す  1 show/flip で出す
  int dirty;u32*back;u32*buf[3];int ready;  // ready: 出来上がった 1 枚の番号、+4 は「新しい」
  int frame,closed,mx,my,mb,head,tail,keepopen;const char*title;u32 hit[8];int rsv[5];   // hit: 押されたことのあるキー (短く押しても見落とさないため)
  u32 keys[8];GEvent ev[256];
} W;
// ----- メモリー ----- 64KB 単位で自分で増やす (呼んだ側の malloc には触らない)
typedef struct Blk{u32 n;struct Blk*next;}Blk;static Blk*fr;
static void*get(u32 n){n=(n+31)&~15;for(Blk**p=&fr;*p;p=&(*p)->next)if((*p)->n>=n&&(*p)->n<=n*2+65536){Blk*b=*p;*p=b->next;return(char*)b+16;}
  u32 pg=(n+65535)>>16;long a=__builtin_wasm_memory_grow(0,pg);if(a<0)die(E_MemFul,"gfx");Blk*b=(Blk*)(a<<16);b->n=pg<<16;return(char*)b+16;}
static void put(void*p){if(p){Blk*b=(Blk*)((char*)p-16);b->next=fr;fr=b;}}
// ----- 描く先と、今の状態 -----
typedef struct{u32*px;int w,h;}Img;
static Img img[1024];static int cur;static Img T;static int cx0,cy0,cx1,cy1;
static u32 col=0xffffffff,src=0xffffffff;static int alp=255,smo=1;static double pw=1;
static u32 dif(int c){return 0xff000000|(c&255)<<16|(c&0xff00)|(c>>16&255);}   // 0xRRGGBB → メモリーの並び
static inline u32 mul(u32 c,u32 a){u32 x=(c&0xff00ff)*a+0x800080,y=(c>>8&0xff00ff)*a+0x800080;x=(x+(x>>8&0xff00ff))>>8&0xff00ff;y=(y+(y>>8&0xff00ff))&0xff00ff00;return x|y;}
static inline void over(u32*d,u32 s){*d=s+mul(*d,255-(s>>24));}
static void setsrc(void){src=mul(col,alp);}
static void whole(void){cx0=cy0=0;cx1=T.w;cy1=T.h;}
#define DIRTY (W.dirty=1)
static inline v128_t mulv(v128_t c16,v128_t a16){v128_t t=wasm_i16x8_add(wasm_i16x8_mul(c16,a16),wasm_i16x8_splat(128));return wasm_u16x8_shr(wasm_i16x8_add(t,wasm_u16x8_shr(t,8)),8);}
static void span(int x,int y,int n,u32 s){          // 同じ色を横に n 個 (範囲は確かめてあること)
  u32*d=T.px+y*T.w+x;u32 ia=255-(s>>24);
  if(!ia){v128_t v=wasm_i32x4_splat(s);for(;n>=4;n-=4,d+=4)wasm_v128_store(d,v);while(n-->0)*d++=s;return;}
  if(ia==255&&!s)return;v128_t v=wasm_i32x4_splat(s),a=wasm_i16x8_splat(ia);
  for(;n>=4;n-=4,d+=4){v128_t q=wasm_v128_load(d);v128_t l=mulv(wasm_u16x8_extend_low_u8x16(q),a),h=mulv(wasm_u16x8_extend_high_u8x16(q),a);wasm_v128_store(d,wasm_i8x16_add(v,wasm_u8x16_narrow_i16x8(l,h)));}
  while(n-->0){over(d,s);d++;}}
static void rect(int x0,int y0,int x1,int y1,u32 s){if(x0<cx0)x0=cx0;if(y0<cy0)y0=cy0;if(x1>cx1)x1=cx1;if(y1>cy1)y1=cy1;if(x0>=x1)return;for(int y=y0;y<y1;y++)span(x0,y,x1-x0,s);}
static inline void dot(int x,int y,u32 s){if(x>=cx0&&x<cx1&&y>=cy0&&y<cy1)over(T.px+y*T.w+x,s);}
// ----- 多角形の塗り ----- 辺ごとに「その行をどれだけ覆うか」を足し込み、左から合計して濃さにする
typedef struct{f32 x0,y0,x1,y1,k;int next;}Edge;
static Edge*E;static int ne,ecap;static f32*acc;static int acap;static int*bucket;static int bcap;static f32 bx0,by0,bx1,by1;
static void pbegin(void){ne=0;bx0=by0=1e9f;bx1=by1=-1e9f;}
static void edge(f32 xa,f32 ya,f32 xb,f32 yb){
  if(ya==yb)return;if(ne==ecap){int c=ecap?ecap*2:1024;Edge*n=get(c*sizeof(Edge));if(ne)__builtin_memcpy(n,E,ne*sizeof(Edge));put(E);E=n;ecap=c;}
  Edge*e=E+ne++;if(ya<yb)e->x0=xa,e->y0=ya,e->x1=xb,e->y1=yb,e->k=1;else e->x0=xb,e->y0=yb,e->x1=xa,e->y1=ya,e->k=-1;
#define MM(x,y) if(x<bx0)bx0=x;if(x>bx1)bx1=x;if(y<by0)by0=y;if(y>by1)by1=y;
  MM(xa,ya)MM(xb,yb)}
static f32*A;static int AW;
static void cell(f32 x0,f32 x1,f32 d){              // 1 行の中の辺の一部。d はその高さ (向きつき)、x は 0..AW
  if(x0>x1){f32 t=x0;x0=x1;x1=t;}int i=(int)x0;f32 fx=x0-i;
  if(x1<=i+1){f32 m=(fx+(x1-i))*.5f;A[i]+=d*(1-m);A[i+1]+=d*m;return;}
  f32 s=1/(x1-x0),a0=.5f*s*(1-fx)*(1-fx);int e=(int)__builtin_ceilf(x1);f32 am=.5f*s*(x1-e+1)*(x1-e+1);A[i]+=d*a0;
  if(e==i+2)A[i+1]+=d*(1-a0-am);else{f32 a1=s*(1.5f-fx);A[i+1]+=d*(a1-a0);for(int x=i+2;x<e-1;x++)A[x]+=d*s;f32 a2=a1+(e-i-3)*s;A[e-1]+=d*(1-a2-am);}A[e]+=d*am;}
static void part(f32 xa,f32 xb,f32 d){              // 左右のはみ出しを切ってから足す
  f32 l=xa<xb?xa:xb,r=xa<xb?xb:xa;if(r<=0){A[0]+=d;return;}if(l>=AW)return;if(l>=0&&r<=AW){cell(xa,xb,d);return;}
  f32 k=d/(r-l);if(l<0){A[0]+=-l*k;l=0;}if(r>AW)r=AW;cell(l,r,(r-l)*k);}
static void cover(int x,int y,int n,f32 c){int a=(int)(c*255+.5f);if(a>0)span(x,y,n,a>=255?src:mul(src,a));}
static void pend(void){
  if(!ne)return;int y0=(int)__builtin_floorf(by0),y1=(int)__builtin_ceilf(by1),x0=(int)__builtin_floorf(bx0),x1=(int)__builtin_ceilf(bx1)+1;if(y0<cy0)y0=cy0;if(y1>cy1)y1=cy1;if(x0<cx0)x0=cx0;if(x1>cx1)x1=cx1;if(y0>=y1||x0>=x1)return;DIRTY;
  AW=x1-x0;if(AW+8>acap){put(acc);acap=AW+4096;acc=get(acap*4);}A=acc;__builtin_memset(A,0,(AW+8)*4);int H=y1-y0;if(H>bcap){put(bucket);bcap=H+2048;bucket=get(bcap*4);}for(int i=0;i<H;i++)bucket[i]=-1;
  for(int i=0;i<ne;i++){Edge*e=E+i;if(e->y1<=y0||e->y0>=y1)continue;int b=e->y0<=y0?0:(int)e->y0-y0;e->next=bucket[b];bucket[b]=i;}
  int live=-1;for(int y=y0;y<y1;y++){for(int i=bucket[y-y0];i>=0;){int n=E[i].next;E[i].next=live;live=i;i=n;}int*lk=&live;int any=0;
    while(*lk>=0){Edge*e=E+*lk;f32 ta=e->y0>y?e->y0:y,tb=e->y1<y+1?e->y1:y+1;if(tb>ta){f32 s=(e->x1-e->x0)/(e->y1-e->y0);part(e->x0+(ta-e->y0)*s-x0,e->x0+(tb-e->y0)*s-x0,(tb-ta)*e->k);any=1;}if(e->y1<=y+1)*lk=e->next;else lk=&e->next;}
    if(!any)continue;f32 s=0;int x=0;while(x<AW){
      if(x+4<=AW){v128_t v=wasm_v128_load(A+x);if(!wasm_v128_any_true(v)){int b=x;do x+=4;while(x+4<=AW&&!wasm_v128_any_true(wasm_v128_load(A+x)));f32 c=__builtin_fabsf(s);if(c>.002f)cover(x0+b,y,x-b,c>1?1:c);continue;}}
      int m=x+4<AW?x+4:AW;for(;x<m;x++){s+=A[x];A[x]=0;f32 c=__builtin_fabsf(s);if(c>.002f)cover(x0+x,y,1,c>1?1:c);}}
    __builtin_memset(A+AW,0,32);}}
// ----- 形 -----
#define R (3.14159265358979/180)
static int steps(double r){double n=__builtin_sqrt(r<0?-r:r)*8+8;return n>720?720:((int)n+3)&~3;}
static void ring(double x,double y,double rx,double ry,int dir){int n=steps(rx>ry?rx:ry);static double cs[724],sn[724];static int cn;if(n!=cn){cn=n;for(int i=0;i<=n;i++)cs[i]=cos(i*2*3.14159265358979/n),sn[i]=sin(i*2*3.14159265358979/n);cs[n]=1;sn[n]=0;}
  for(int i=0;i<n;i++){f32 a=x+rx*cs[i],b=y+ry*sn[i],c=x+rx*cs[i+1],d=y+ry*sn[i+1];if(dir>0)edge(a,b,c,d);else edge(c,d,a,b);}}
static void seg(double x1,double y1,double x2,double y2,double w){double dx=x2-x1,dy=y2-y1,l=__builtin_sqrt(dx*dx+dy*dy);if(l<1e-9)return;double nx=-dy/l*w/2,ny=dx/l*w/2;edge(x1+nx,y1+ny,x1-nx,y1-ny);edge(x1-nx,y1-ny,x2-nx,y2-ny);edge(x2-nx,y2-ny,x2+nx,y2+ny);edge(x2+nx,y2+ny,x1+nx,y1+ny);}
static int isi(double v){return v==__builtin_floor(v)&&__builtin_fabs(v)<1e8;}
static int clipl(double*a,double*b,double*c,double*d){ // 遠くへはみ出す線を、範囲の少し外で切る
  double t0=0,t1=1,dx=*c-*a,dy=*d-*b,p[4]={-dx,dx,-dy,dy},q[4]={*a-(cx0-2),cx1+2-*a,*b-(cy0-2),cy1+2-*b};for(int i=0;i<4;i++){if(p[i]==0){if(q[i]<0)return 0;continue;}double r=q[i]/p[i];if(p[i]<0){if(r>t1)return 0;if(r>t0)t0=r;}else{if(r<t0)return 0;if(r<t1)t1=r;}}double x=*a,y=*b;*a=x+t0*dx;*b=y+t0*dy;*c=x+t1*dx;*d=y+t1*dy;return 1;}
static void thin(double x1,double y1,double x2,double y2){ // 太さ 1 の線
  if(isi(x1)&&isi(y1)&&isi(x2)&&isi(y2)&&(x1==x2||y1==y2)){int a=x1<x2?x1:x2,b=y1<y2?y1:y2;double la=x1>x2?x1:x2,lb=y1>y2?y1:y2;rect(a,b,la+1,lb+1,src);return;}
  if(!clipl(&x1,&y1,&x2,&y2))return;double dx=x2-x1,dy=y2-y1;int st=__builtin_fabs(dy)>__builtin_fabs(dx);if(st){double t=x1;x1=y1;y1=t;t=x2;x2=y2;y2=t;}if(x1>x2){double t=x1;x1=x2;x2=t;t=y1;y1=y2;y2=t;}
  double g=x2-x1<1e-9?0:(y2-y1)/(x2-x1);int a=(int)__builtin_floor(x1+.5),b=(int)__builtin_floor(x2+.5);double y=y1+g*(a-x1);
  if(!smo){for(int x=a;x<=b;x++,y+=g){int v=(int)__builtin_floor(y+.5);st?dot(v,x,src):dot(x,v,src);}return;}
  long long Y=(long long)(y*65536),G=(long long)(g*65536);int lo=st?cy0:cx0,hi=st?cy1:cx1,l2=st?cx0:cy0,h2=st?cx1:cy1,sx=st?T.w:1,sy=st?1:T.w;for(int x=a;x<=b;x++,Y+=G){if(x<lo||x>=hi)continue;int v=(int)(Y>>16),f=(int)(Y>>8&255);u32*p=T.px+(long)x*sx+(long)v*sy;if(v>=l2&&v<h2)over(p,mul(src,255-f));if(f&&v+1>=l2&&v+1<h2)over(p+sy,mul(src,f));}}
API(void,line,(double x1,double y1,double x2,double y2)){DIRTY;if(pw<=1.001||!smo&&pw<2){thin(x1,y1,x2,y2);return;}pbegin();seg(x1+.5,y1+.5,x2+.5,y2+.5,pw);pend();}
API(void,bar,(double x,double y,double w,double h)){if(!smo)x=__builtin_floor(x+.5),y=__builtin_floor(y+.5),w=__builtin_floor(w+.5),h=__builtin_floor(h+.5);if(w<0)x+=w,w=-w;if(h<0)y+=h,h=-h;if(!(w<1e9&&h<1e9))return;DIRTY;if(isi(x)&&isi(y)&&isi(w)&&isi(h)){rect(x,y,x+w,y+h,src);return;}pbegin();edge(x,y,x,y+h);edge(x+w,y+h,x+w,y);pend();}
API(void,box,(double x,double y,double w,double h)){double p=pw<1?1:pw;if(w<0)x+=w,w=-w;if(h<0)y+=h,h=-h;if(w<=2*p||h<=2*p){g_bar(x,y,w,h);return;}g_bar(x,y,w,p);g_bar(x,y+h-p,w,p);g_bar(x,y+p,p,h-2*p);g_bar(x+w-p,y+p,p,h-2*p);}
API(void,ellipse,(double x,double y,double rx,double ry)){pbegin();ring(x,y,rx,ry,1);pend();}
API(void,disc,(double x,double y,double r)){g_ellipse(x,y,r,r);}
API(void,circle,(double x,double y,double r)){pbegin();ring(x,y,r+pw/2,r+pw/2,1);if(r>pw/2)ring(x,y,r-pw/2,r-pw/2,-1);pend();}
API(void,round,(double x,double y,double w,double h,double r)){if(r>w/2)r=w/2;if(r>h/2)r=h/2;if(r<=0){g_bar(x,y,w,h);return;}pbegin();int n=steps(r)/4;double X[4]={x+w-r,x+r,x+r,x+w-r},Y[4]={y+h-r,y+h-r,y+r,y+r},px=x+w,py=y+h-r;for(int q=0;q<4;q++)for(int i=0;i<=n;i++){double a=(q+(double)i/n)*90*R,nx=X[q]+r*cos(a),ny=Y[q]+r*sin(a);edge(px,py,nx,ny);px=nx;py=ny;}edge(px,py,x+w,y+h-r);pend();}
static void fan(double x,double y,double r,double r2,double a,double b){if(b<a){double t=a;a=b;b=t;}if(b-a>360)b=a+360;int n=(int)(steps(r)*(b-a)/360)+2;double px=x+r2*cos(a*R),py=y+r2*sin(a*R),sx=px,sy=py;for(int i=0;i<=n;i++){double t=(a+(b-a)*i/n)*R,nx=x+r*cos(t),ny=y+r*sin(t);edge(px,py,nx,ny);px=nx;py=ny;}if(r2>0)for(int i=n;i>=0;i--){double t=(a+(b-a)*i/n)*R,nx=x+r2*cos(t),ny=y+r2*sin(t);edge(px,py,nx,ny);px=nx;py=ny;}edge(px,py,sx,sy);}
API(void,pie,(double x,double y,double r,double a,double b)){pbegin();fan(x,y,r,0,a,b);pend();}
API(void,arc,(double x,double y,double r,double a,double b)){pbegin();fan(x,y,r+pw/2,r>pw/2?r-pw/2:1e-9,a,b);pend();}
API(void,poly,(const double*p,int n)){if(n<3)return;pbegin();for(int i=0;i<n;i++){int j=i+1<n?i+1:0;edge(p[i*2],p[i*2+1],p[j*2],p[j*2+1]);}pend();}
API(void,tri,(double a,double b,double c,double d,double e,double f)){double p[6]={a,b,c,d,e,f};g_poly(p,3);}
API(void,polyline,(const double*p,int n)){DIRTY;if(pw<=1.001||!smo&&pw<2){for(int i=1;i<n;i++)thin(p[i*2-2],p[i*2-1],p[i*2],p[i*2+1]);return;}pbegin();for(int i=0;i<n;i++){if(i)seg(p[i*2-2]+.5,p[i*2-1]+.5,p[i*2]+.5,p[i*2+1]+.5,pw);if(pw>2&&i&&i<n-1)ring(p[i*2]+.5,p[i*2+1]+.5,pw/2,pw/2,1);}pend();}
API(void,pset,(double x,double y)){DIRTY;if(pw>1.5&&smo){g_disc(x+.5,y+.5,pw/2);return;}dot((int)__builtin_floor(x+.5),(int)__builtin_floor(y+.5),src);}
API(int,pget,(int x,int y)){if(x<0||y<0||x>=T.w||y>=T.h)return-1;u32 c=T.px[y*T.w+x];return(c&255)<<16|(c&0xff00)|(c>>16&255);}
static int veil;static double vunit=1;static int glm;static void(*glswap)(int,int,int,void*);static void(*glclose)(void);
API(void,clear,(int c)){DIRTY;u32 s=(cur||glm||veil)&&c==-1?0:dif(c);u32*d=T.px;v128_t v=wasm_i32x4_splat(s);int n=T.w*T.h,i=0;for(;i+4<=n;i+=4)wasm_v128_store(d+i,v);for(;i<n;i++)d[i]=s;}
API(void,grad,(double x,double y,double w,double h,int a,int b)){DIRTY;int X=x,Y=y,H=h;for(int i=0;i<H;i++){int t=H>1?i*256/(H-1):0,c=0;for(int k=0;k<24;k+=8)c|=((a>>k&255)*(256-t)+(b>>k&255)*t)>>8<<k;rect(X,Y+i,X+(int)w,Y+i+1,mul(dif(c),alp));}}
API(void,fill,(int x,int y)){if(x<cx0||y<cy0||x>=cx1||y>=cy1)return;DIRTY;int w=T.w;u32*p=T.px,o=p[y*w+x],s=src|0xff000000;if(alp<255)s=src+mul(o,255-(src>>24));if(o==s)return;int cap=65536,n=0,*st=get(cap*4);st[n++]=y*w+x;
  while(n){int i=st[--n];if(p[i]!=o)continue;int Y=i/w,a=i%w,b=a;u32*r=p+Y*w;while(a>cx0&&r[a-1]==o)a--;while(b<cx1-1&&r[b+1]==o)b++;for(int k=a;k<=b;k++)r[k]=s;for(int d=-1;d<=1;d+=2){int q=Y+d;if(q<cy0||q>=cy1)continue;u32*z=p+q*w;for(int k=a;k<=b;k++)if(z[k]==o&&(k==a||z[k-1]!=o)){if(n==cap){int*t=get(cap*8);__builtin_memcpy(t,st,cap*4);put(st);st=t;cap*=2;}st[n++]=q*w+k;}}}put(st);}
// ----- 状態 -----
API(void,color,(int c)){col=dif(c);setsrc();}API(void,alpha,(int a)){alp=a<0?0:a>255?255:a;setsrc();}API(void,pen,(double w)){pw=w<.1?.1:w;}API(void,smooth,(int on)){smo=on;}
API(void,clip,(int x,int y,int w,int h)){if(w<=0||h<=0){whole();return;}cx0=x<0?0:x;cy0=y<0?0:y;cx1=x+w>T.w?T.w:x+w;cy1=y+h>T.h?T.h:y+h;}
API(int,width,(void)){return T.w;}API(int,height,(void)){return T.h;}API(u32*,pixels,(void)){DIRTY;return T.px;}
API(int,rgb,(int r,int g,int b)){return(r&255)<<16|(g&255)<<8|(b&255);}
API(int,hsv,(double h,double s,double v)){h=h/60;h-=__builtin_floor(h/6)*6;int c=0;for(int i=0;i<3;i++){double k=h+(i==0?5:i==1?3:1);if(k>=6)k-=6;double m=k<4-k?k:4-k;if(m>1)m=1;if(m<0)m=0;c=c<<8|(int)(v*(1-s*m)*255+.5);}return c;}
// ----- 文字 ----- 1 字ずつ形をもらって控えておく (形は、ブラウザーの持っている書体)
typedef struct{u32 key;int w,h,ox,oy;f32 adv;u8*a;}Gl;static Gl gl[4096];static int ngl;static u8*pool;static u32 pu;static double fsz=16;static int fst;
#define POOL (4<<20)
static Gl*glyph(u32 cp){u32 sz=(u32)(fsz*4+.5),k=(cp*0x9e3779b1u)^(sz<<8|fst)*0x85ebca6bu;if(!k)k=1;u32 h=k>>16&4095;for(;gl[h].key;h=(h+1)&4095)if(gl[h].key==k)return gl+h;
  if(!pool)pool=get(POOL);if(ngl>3000||pu+300000>POOL){__builtin_memset(gl,0,sizeof gl);ngl=0;pu=0;return glyph(cp);}struct{int w,h,ox,oy;double adv;}o={0};int r=F_Glyph(cp,fsz,fst,&o,0);if(r<0)die(r,"gfx");Gl*g=gl+h;g->w=o.w;g->h=o.h;g->ox=o.ox;g->oy=o.oy;g->adv=o.adv;g->a=pool+pu;if(o.w*o.h>300000)g->w=g->h=0;else if(o.w*o.h)F_Glyph(cp,fsz,fst,g->a,o.w*o.h);pu+=g->w*g->h;ngl++;g->key=k;return g;}
static u32 utf(const u8**q){const u8*p=*q;u32 c=*p++;if(c>=0xf0&&p[0]&&p[1]&&p[2])c=(c&7)<<18|(p[0]&63)<<12|(p[1]&63)<<6|p[2]&63,p+=3;else if(c>=0xe0&&c<0xf0&&p[0]&&p[1])c=(c&15)<<12|(p[0]&63)<<6|p[1]&63,p+=2;else if(c>=0xc0&&c<0xe0&&p[0])c=(c&31)<<6|*p++&63;*q=p;return c;}
API(void,font,(double s,int st)){fsz=s<4?4:s>300?300:s;fst=st;}
API(double,textw,(const char*s)){double m=0,x=0;for(const u8*p=(u8*)s;*p;){u32 c=utf(&p);if(c==10){if(x>m)m=x;x=0;}else x+=glyph(c)->adv;}return x>m?x:m;}
API(void,text,(double x,double y,const char*s)){DIRTY;double X=x;for(const u8*p=(u8*)s;*p;){u32 c=utf(&p);if(c==10){x=X;y+=__builtin_ceil(fsz*1.3);continue;}Gl*g=glyph(c);int bx=(int)__builtin_floor(x+.5)+g->ox,by=(int)__builtin_floor(y+.5)+g->oy;
  for(int j=0;j<g->h;j++){int yy=by+j;if(yy<cy0||yy>=cy1)continue;int a=bx<cx0?cx0-bx:0,b=bx+g->w>cx1?cx1-bx:g->w;const u8*m=g->a+j*g->w;u32*d=T.px+yy*T.w+bx;for(int i=a;i<b;i++)if(m[i])over(d+i,m[i]==255?src:mul(src,m[i]));}x+=g->adv;}}
// ----- 絵 ----- 中身は「色に濃さを掛けた」形
static Img*im(int i){return i>0&&i<1024&&img[i].px?img+i:0;}
API(int,image,(int w,int h)){if(w<1||h<1||w>16384||h>16384)return 0;for(int i=1;i<1024;i++)if(!img[i].px){img[i].w=w;img[i].h=h;img[i].px=get(w*h*4);__builtin_memset(img[i].px,0,w*h*4);return i;}return 0;}
API(void,target,(int i)){Img*p=im(i);if(cur==0)img[0]=T;if(p)T=*p,cur=i;else T=img[0],cur=0;whole();}
API(void,drop,(int i)){Img*p=im(i);if(!p)return;if(cur==i)g_target(0);put(p->px);p->px=0;}
API(int,imgw,(int i)){Img*p=im(i);return p?p->w:0;}API(int,imgh,(int i)){Img*p=im(i);return p?p->h:0;}
API(int,load,(const char*f)){int p=I_Open(f,1);if(p<0)return p;Stat s;I_GetStt(p,SS_FD,&s);u32 n=s.size;u8*b=get(n+16);int r=I_Read(p,b,n);I_Close(p);int wh[2]={0,0};if(r>=0)r=F_Decode(b,n,wh);put(b);if(r<0)return r;int i=g_image(wh[0],wh[1]);if(!i)return-E_MemFul;F_Decoded(img[i].px);u32*q=img[i].px;for(int k=0;k<wh[0]*wh[1];k++)if(q[k]>>24!=255)q[k]=mul(q[k]|0xff000000,q[k]>>24);return i;}
API(void,draw,(int i,double x,double y)){Img*p=im(i);if(!p)return;DIRTY;int X=(int)__builtin_floor(x+.5),Y=(int)__builtin_floor(y+.5),a=X<cx0?cx0-X:0,b=X+p->w>cx1?cx1-X:p->w;if(a>=b)return;v128_t A8=wasm_i16x8_splat(alp),F1=wasm_i16x8_splat(255);
  for(int j=0;j<p->h;j++){int yy=Y+j;if(yy<cy0||yy>=cy1)continue;const u32*s=p->px+j*p->w+a;u32*d=T.px+yy*T.w+X+a;int n=b-a;
    for(;n>=4;n-=4,s+=4,d+=4){v128_t q=wasm_v128_load(s),t=wasm_v128_load(d);v128_t l=wasm_u16x8_extend_low_u8x16(q),h=wasm_u16x8_extend_high_u8x16(q);if(alp<255)l=mulv(l,A8),h=mulv(h,A8);v128_t la=wasm_i16x8_sub(F1,wasm_i16x8_shuffle(l,l,3,3,3,3,7,7,7,7)),ha=wasm_i16x8_sub(F1,wasm_i16x8_shuffle(h,h,3,3,3,3,7,7,7,7));l=wasm_i16x8_add(l,mulv(wasm_u16x8_extend_low_u8x16(t),la));h=wasm_i16x8_add(h,mulv(wasm_u16x8_extend_high_u8x16(t),ha));wasm_v128_store(d,wasm_u8x16_narrow_i16x8(l,h));}
    for(;n>0;n--,s++,d++){u32 c=alp<255?mul(*s,alp):*s;if(c)over(d,c);}}}
API(void,sprite,(int i,double x,double y,double sc,double an)){Img*p=im(i);if(!p||sc==0)return;DIRTY;double c=cos(an*R),s=sin(an*R),hw=p->w*__builtin_fabs(sc)/2+1,hh=p->h*__builtin_fabs(sc)/2+1,ex=__builtin_fabs(c)*hw+__builtin_fabs(s)*hh,ey=__builtin_fabs(s)*hw+__builtin_fabs(c)*hh;
  int x0=(int)__builtin_floor(x-ex),x1=(int)__builtin_ceil(x+ex),y0=(int)__builtin_floor(y-ey),y1=(int)__builtin_ceil(y+ey);if(x0<cx0)x0=cx0;if(y0<cy0)y0=cy0;if(x1>cx1)x1=cx1;if(y1>cy1)y1=cy1;double ux=c/sc,uy=s/sc;int w=p->w,h=p->h;const u32*q=p->px;int DX=(int)(ux*65536),DY=(int)(-uy*65536);
  for(int j=y0;j<y1;j++){double rx=x0+.5-x,ry=j+.5-y,u=rx*ux+ry*uy+w/2.,v=-rx*uy+ry*ux+h/2.;if(smo)u-=.5,v-=.5;long long U=(long long)(u*65536),V=(long long)(v*65536);int ka=x0,kb=x1;
    // この行で絵の中に入る範囲だけを回る
    for(int q=0;q<2;q++){double b=q?v:u,g=q?-uy:ux,lim=q?h:w;if(__builtin_fabs(g)<1e-9){if(b<-1||b>=lim)kb=ka;continue;}double l=(-1.01-b)/g,r=(lim+.01-b)/g;if(l>r){double t=l;l=r;r=t;}if(x0+l>ka)ka=x0+(int)l;if(x0+r+1<kb)kb=x0+(int)(r+1);}
    if(ka>=kb)continue;U+=(long long)DX*(ka-x0);V+=(long long)DY*(ka-x0);u32*d=T.px+j*T.w+ka;
    for(int k=ka;k<kb;k++,d++,U+=DX,V+=DY){int a=(int)(U>>16),b=(int)(V>>16);u32 o;if(!smo){if((u32)a>=(u32)w||(u32)b>=(u32)h)continue;o=q[b*w+a];}else{if(a<-1||b<-1||a>=w||b>=h)continue;u32 fx=(U>>8)&255,fy=(V>>8)&255;
#define P(m,n) ((u32)(m)<(u32)w&&(u32)(n)<(u32)h?q[(n)*w+(m)]:0)
      u32 g0=P(a,b),g1=P(a+1,b),g2=P(a,b+1),g3=P(a+1,b+1);if(!(g0|g1|g2|g3))continue;if(g0==g1&&g0==g2&&g0==g3)o=g0;else{
#define MIX(p,q,f) ((((p)&0xff00ff)*(256-(f))+((q)&0xff00ff)*(f))>>8&0xff00ff)|((((p)>>8&0xff00ff)*(256-(f))+((q)>>8&0xff00ff)*(f))&0xff00ff00)
        u32 t=MIX(g0,g1,fx),e=MIX(g2,g3,fx);o=MIX(t,e,fy);}}
      if(alp<255)o=mul(o,alp);if(o>>24==255)*d=o;else if(o)over(d,o);}}}
// ----- 窓 -----
static double due,per=1000./60;static int fseen,opened;
static void leave(void){if(W.closed&&!W.keepopen)F_Exit(0);}
API(int,open,(const char*t,int w,int h)){if(opened)return 0;if(w<1||h<1||w>8192||h>8192)die(207,"gfx");W.ver=1;W.w=w;W.h=h;W.title=t;W.back=get(w*h*4);for(int i=0;i<3;i++)W.buf[i]=get(w*h*4);W.ready=1;W.mx=W.my=-1;if(cur==0)T=(Img){W.back,w,h};img[0]=(Img){W.back,w,h};whole();g_clear(veil?-1:0);int r=F_Win(&W);if(r<0)die(r,"gfx");opened=1;due=F_Tick();return 0;}
// 端末の上に重ねる、透けた窓 (rsv[1] が印)。大きさは端末に合わせる。細かい画面でも、絵は 1.5 倍までにして軽くする
API(int,overlay,(void)){if(opened)return 0;int s=F_WinCtl(0,19,0);if(s<=0)return s?s:-208;double u=F_WinCtl(0,18,0)/1000.;vunit=u<1?1:u>1.5?1.5:u;int w=(s&65535)*vunit,h=(s>>16)*vunit;if(w<1||h<1)return-208;veil=1;W.rsv[1]=1;W.mode=1;return g_open("overlay",w,h);}
API(double,unit,(void)){return vunit;}
// 画面の側は「色に濃さを掛けていない」形で受け取るので、透けた窓では戻しながら写す
static void unmul(u32*d,const u32*s,int n){static u32 inv[256];if(!inv[1])for(int i=1;i<256;i++)inv[i]=(255*65536+i/2)/i;for(int i=0;i<n;i++){u32 c=s[i],a=c>>24;if(a-1>=254){d[i]=c;continue;}u32 k=inv[a],r=((c&255)*k+32768)>>16,g=((c>>8&255)*k+32768)>>16,b=((c>>16&255)*k+32768)>>16;d[i]=a<<24|(b>255?255:b)<<16|(g>255?255:g)<<8|(r>255?255:r);}}
static void need(void){if(!opened)g_open("",640,480);}
static int wr;static u32 was[8];
static void glout(int sync){for(int i=0;i<8;i++)was[i]=__atomic_exchange_n(W.hit+i,0,__ATOMIC_SEQ_CST);void*ov=0;if(W.dirty){W.dirty=0;ov=W.buf[wr];__builtin_memcpy(ov,W.back,W.w*W.h*4);wr=(wr+1)%3;}glswap(sync,W.w,W.h,ov);leave();}
API(void*,window,(void)){need();W.mode=1;return&W;}
API(int,gl,(int samples)){need();if(glm)return 0;if(veil)return-208;int m=F_Link("gl");if(m<0)die(m,"gfx");int(*o)(void*,int,int,int)=(void*)F_Entry(m,"gl_open");glswap=(void*)F_Entry(m,"gl_swap");glclose=(void*)F_Entry(m,"gl_close");int r=o(&W,W.w,W.h,samples);if(r<0)return r;glm=1;W.mode=1;wr=0;g_clear(-1);W.dirty=0;return 0;}
API(void,flip,(void)){need();if(glm){glout(0);return;}W.mode=1;for(int i=0;i<8;i++)was[i]=__atomic_exchange_n(W.hit+i,0,__ATOMIC_SEQ_CST);if(veil)unmul(W.buf[wr],W.back,W.w*W.h);else __builtin_memcpy(W.buf[wr],W.back,W.w*W.h*4);wr=__atomic_exchange_n(&W.ready,wr|4,__ATOMIC_SEQ_CST)&3;leave();F_ID();}
__attribute__((target("atomics"))) static void sleepon(int*p,int v){__builtin_wasm_memory_atomic_wait32(p,v,100000000);}
API(void,show,(void)){if(glm)glout(1);else g_flip();for(;;){int f;while((f=__atomic_load_n(&W.frame,__ATOMIC_SEQ_CST))==fseen){sleepon(&W.frame,fseen);leave();F_ID();}fseen=f;if(per==0||F_Tick()>=due-4)break;}double n=F_Tick();if(n-due>60)due=n;due+=per;}
API(void,fps,(double n)){per=n>0?1000/n:0;}
API(void,close,(void)){if(opened){if(glm)glclose(),glm=0;F_Win(0);put(W.back);for(int i=0;i<3;i++)put(W.buf[i]);opened=0;W.mode=W.closed=W.keepopen=W.head=W.tail=wr=0;veil=W.rsv[1]=0;}}
API(void,keepopen,(int on)){W.keepopen=on;}API(double,time,(void)){return F_Tick();}
static int idle;static void rest(void){leave();F_ID();if(++idle>100)F_Sleep(1);}
API(int,event,(GEvent*e)){need();int t=W.tail;if(__atomic_load_n(&W.head,__ATOMIC_SEQ_CST)==t){e->type=0;rest();return 0;}*e=W.ev[t&255];__atomic_store_n(&W.tail,t+1,__ATOMIC_SEQ_CST);idle=0;leave();return 1;}
API(int,wait,(GEvent*e)){need();for(;;){int h=__atomic_load_n(&W.head,__ATOMIC_SEQ_CST);if(h!=W.tail)return g_event(e);sleepon(&W.head,h);leave();F_ID();}}
API(int,key,(void)){GEvent e;while(g_event(&e)){if(e.type==EV_CHAR)return e.b;if(e.type==EV_KEY)return e.b?e.b:256+e.a;}return 0;}
API(int,down,(int k)){if(k<0||k>255)return 0;u32 m=1u<<(k&31);if(!W.mode){leave();F_ID();return((W.keys[k>>5]|__atomic_fetch_and(W.hit+(k>>5),~m,__ATOMIC_SEQ_CST))&m)!=0;}return((W.keys[k>>5]|W.hit[k>>5]|was[k>>5])&m)!=0;}
API(int,mousex,(void)){return W.mx;}API(int,mousey,(void)){return W.my;}API(int,mouseb,(void)){leave();return W.mb;}
// ----- 入口 ----- 表を渡す (C など)。名前でも 1 つずつ F$Entry で取り出せる
static GfxApi A_;
EXPORT("api") const GfxApi*api(void){
#define SET(r,n,a,c) A_.n=g_##n;
  GFX_LIST(SET) return&A_;}
// BASIC09 の RUN gfx("line",x1,y1,x2,y2): 引数は番地と大きさの組で来る。i 整数 d 実数 s 文字列 I 返す整数 D 返す実数
typedef struct{char*p;int n;}Arg;
static double num(Arg*a){return a->n==8?*(double*)a->p:a->n==4?*(int*)a->p:*(u8*)a->p;}static int in(Arg*a){return a->n==4?*(int*)a->p:(int)__builtin_floor(num(a)+.5);}
static void ret(Arg*a,double v){if(a->n==8)*(double*)a->p=v;else if(a->n==4)*(int*)a->p=(int)v;else*(u8*)a->p=(u8)v;}
static const char*zs(Arg*a){static char b[2][4100];static int k;char*o=b[k^=1];int i=0;while(i<a->n&&i<4096&&(u8)a->p[i]!=255)o[i]=a->p[i],i++;o[i]=0;return o;}
static int eq(Arg*a,const char*s){int i=0;for(;i<a->n&&(u8)a->p[i]!=255;i++){int c=a->p[i];if(c>='A'&&c<='Z')c+=32;if(c!=s[i]||!s[i])return 0;}return!s[i];}
#define D(i) num(a+i)
#define I(i) in(a+i)
#define F(s,k,x) if(eq(a,s)){if(n!=k+1)return 56;x;return 0;}
EXPORT("gfx_v") int gfx_v(int n,Arg*a){if(n<1)return 56;
F("open",3,g_open(zs(a+1),I(2),I(3)))F("close",0,g_close())F("show",0,g_show())F("flip",0,g_flip())F("fps",1,g_fps(D(1)))F("clear",1,g_clear(I(1)))F("clear",0,g_clear(0))F("color",1,g_color(I(1)))F("alpha",1,g_alpha(I(1)))F("pen",1,g_pen(D(1)))F("smooth",1,g_smooth(I(1)))F("clip",4,g_clip(I(1),I(2),I(3),I(4)))
F("pset",2,g_pset(D(1),D(2)))F("pget",3,ret(a+3,g_pget(I(1),I(2))))F("line",4,g_line(D(1),D(2),D(3),D(4)))F("box",4,g_box(D(1),D(2),D(3),D(4)))F("bar",4,g_bar(D(1),D(2),D(3),D(4)))F("round",5,g_round(D(1),D(2),D(3),D(4),D(5)))F("grad",6,g_grad(D(1),D(2),D(3),D(4),I(5),I(6)))F("circle",3,g_circle(D(1),D(2),D(3)))F("disc",3,g_disc(D(1),D(2),D(3)))F("ellipse",4,g_ellipse(D(1),D(2),D(3),D(4)))F("arc",5,g_arc(D(1),D(2),D(3),D(4),D(5)))F("pie",5,g_pie(D(1),D(2),D(3),D(4),D(5)))F("tri",6,g_tri(D(1),D(2),D(3),D(4),D(5),D(6)))F("fill",2,g_fill(I(1),I(2)))
F("font",2,g_font(D(1),I(2)))F("text",3,g_text(D(1),D(2),zs(a+3)))F("textw",2,ret(a+2,g_textw(zs(a+1))))F("image",3,ret(a+3,g_image(I(1),I(2))))F("load",2,ret(a+2,g_load(zs(a+1))))F("drop",1,g_drop(I(1)))F("size",3,(ret(a+2,g_imgw(I(1))),ret(a+3,g_imgh(I(1)))))F("target",1,g_target(I(1)))F("draw",3,g_draw(I(1),D(2),D(3)))F("sprite",5,g_sprite(I(1),D(2),D(3),D(4),D(5)))
F("overlay",0,({int r=g_overlay();if(r<0)return-r;}))F("unit",1,ret(a+1,g_unit()))F("rgb",4,ret(a+4,g_rgb(I(1),I(2),I(3))))F("hsv",4,ret(a+4,g_hsv(D(1),D(2),D(3))))F("mouse",3,(ret(a+1,W.mx),ret(a+2,W.my),ret(a+3,g_mouseb())))F("key",1,ret(a+1,g_key()))F("down",2,ret(a+2,g_down(I(1))))F("wait",1,({GEvent e;do g_wait(&e);while(e.type!=EV_KEY&&e.type!=EV_CHAR&&e.type!=EV_DOWN);ret(a+1,e.type==EV_DOWN?0:e.b?e.b:256+e.a);}))
return 43;}
