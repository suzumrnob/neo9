// fly: 端末の上を、透けた絵が数秒だけ流れる。打つじゃまはしない (窓ではなく、キーもマウスも素通しする)
//   fly santa            入っている絵: santa geese sakura hanabi balloon snow
//   fly neko.png         自分の絵 (PNG JPEG など。背景の透けた PNG がきれい)
//   fly -next [絵...]    呼ぶたびに次の絵に入れ替わる。絵の代わりにディレクトリも書ける
#include "os9.h"
#include "gfx.h"
#define PI 3.14159265358979
#define TURN (2*PI)
static double W,H,U;                       // 広さと、画面の 1 点の細かさ
static double T,LEN;                       // 始まってからの秒と、全体の長さ
static double rnd(void){static unsigned s=0;if(!s)s=(unsigned)F_Time()|1;s^=s<<13;s^=s>>17;s^=s<<5;return s/4294967296.;}
static double rr(double a,double b){return a+(b-a)*rnd();}
static double lim(double x){return x<0?0:x>1?1:x;}
// ----- 小さな絵筆 ----- 絵の中の座標を、置く場所・大きさ・傾きで画面に移す
static double ox,oy,os_=1,oc=1,on;
static void at(double x,double y,double s,double a){ox=x;oy=y;os_=s;oc=cos(a);on=sin(a);}
static double X(double x,double y){return ox+(x*oc-y*on)*os_;}
static double Y(double x,double y){return oy+(x*on+y*oc)*os_;}
static void poly(const double*p,int n){double q[160];if(n>80)n=80;for(int i=0;i<n;i++)q[i*2]=X(p[i*2],p[i*2+1]),q[i*2+1]=Y(p[i*2],p[i*2+1]);gfx_poly(q,n);}
static void egg(double x,double y,double rx,double ry,double a){double p[72];double c=cos(a),s=sin(a);for(int i=0;i<36;i++){double t=i*TURN/36,u=rx*cos(t),v=ry*sin(t);p[i*2]=x+u*c-v*s;p[i*2+1]=y+u*s+v*c;}poly(p,36);}
static void dot(double x,double y,double r){gfx_disc(X(x,y),Y(x,y),r*os_);}
static void bone(double x1,double y1,double x2,double y2,double w){gfx_pen(w*os_);gfx_line(X(x1,y1),Y(x1,y1),X(x2,y2),Y(x2,y2));dot(x1,y1,w/2);dot(x2,y2,w/2);}
// なめらかな曲線の帯
static void curve(double x0,double y0,double x1,double y1,double x2,double y2,double w){double a=x0,b=y0;for(int i=1;i<=14;i++){double t=i/14.,u=1-t,x=u*u*x0+2*u*t*x1+t*t*x2,y=u*u*y0+2*u*t*y1+t*t*y2;bone(a,b,x,y,w);a=x;b=y;}}
static void star(double x,double y,double r,double a){double p[16];for(int i=0;i<8;i++){double t=a+i*PI/4,q=i&1?r*.32:r;p[i*2]=x+q*cos(t);p[i*2+1]=y+q*sin(t);}poly(p,8);}
// ----- 粒 -----
typedef struct{double x,y,vx,vy,a,va,r,life,age;int c,k;}Bit;
static Bit bit[1200];static int nb;
static Bit*add(void){if(nb==1200)return bit;bit[nb]=(Bit){0};return bit+nb++;}
static void move(double dt,double g){for(int i=0;i<nb;){Bit*b=bit+i;b->x+=b->vx*dt;b->y+=b->vy*dt;b->vy+=g*dt;b->a+=b->va*dt;b->age+=dt;if(b->life&&b->age>b->life)bit[i]=bit[--nb];else i++;}}
// ----- 絵 1: サンタとトナカイ -----
static void deer(double x,double y,double s,double tilt,double ph,int red){
  at(x,y,s,tilt);double bob=2.5*sin(ph*2);int fur=0xa9713f,dark=0x7c4f2a,lite=0xe6c79c;
  for(int k=0;k<4;k++){double hip=k<2?-19:17,p=ph+(k<2?0:PI*.85)+(k&1?.55:0),a=.75*sin(p),b=a+(k<2?.55:-.2)+.55*cos(p);double kx=hip+15*sin(a),ky=8+bob+15*cos(a),fx=kx+15*sin(b),fy=ky+15*cos(b);gfx_color(k&1?dark:fur);bone(hip,8+bob,kx,ky,7);bone(kx,ky,fx,fy,5);gfx_color(0x3c2a1e);bone(fx,fy,fx+2,fy+1,6);}
  gfx_color(lite);egg(-32,-8+bob,8,5,-.7);gfx_color(fur);egg(0,2+bob,30,15,-.06);gfx_color(lite);egg(4,10+bob,19,6,-.04);
  gfx_color(fur);bone(22,-2+bob,34,-24+bob,14);
  gfx_color(0x5d3d22);double hx=36,hy=-34+bob;curve(hx-3,hy-8,hx-16,hy-20,hx-9,hy-36,3.6);bone(hx-11,hy-22,hx-22,hy-28,3);curve(hx+3,hy-8,hx+2,hy-22,hx+13,hy-34,3.6);bone(hx+5,hy-22,hx+17,hy-22,3);
  gfx_color(dark);egg(hx-13,hy-5,8,4,.5);gfx_color(fur);egg(hx+2,hy,15,12,.2);gfx_color(lite);egg(hx+13,hy+4,10,7.5,.2);
  if(red){gfx_alpha(70);gfx_color(0xff4a3a);dot(hx+22,hy+2,11);gfx_alpha(255);}gfx_color(red?0xf0342c:0x3c2a1e);dot(hx+21,hy+2,red?5.5:4);if(red){gfx_color(0xffffff);dot(hx+19.6,hy+.4,1.5);}
  gfx_color(0x2a1c14);dot(hx+5,hy-3,2.8);gfx_color(0xffffff);dot(hx+5.9,hy-4,1);gfx_alpha(110);gfx_color(0xff8f7a);dot(hx+3,hy+5,3.4);gfx_alpha(255);
  gfx_color(0xd0202c);bone(23,-15+bob,37,-11+bob,6);gfx_color(0xffd24a);dot(33,-8+bob,3.6);gfx_color(0xd0202c);bone(-3,-13+bob,1,16+bob,4);}
static void sleigh(double x,double y,double s,double tilt,double ph){
  at(x,y,s,tilt);double sway=1.6*sin(ph);
  gfx_color(0xf2c14e);curve(-52,40,10,44,56,38,5);curve(56,38,74,34,66,20,5);bone(-32,26,-34,39,4);bone(28,26,30,40,4);
  // 袋と贈りもの
  gfx_color(0x35a867);{double p[]={-46,-26,-26,-32,-20,-12,-40,-6};poly(p,4);}gfx_color(0xffe07a);bone(-36,-29,-30,-9,3);gfx_color(0x4a90e2);{double p[]={-22,-40,-4,-38,-6,-18,-24,-20};poly(p,4);}gfx_color(0xffffff);bone(-13,-39,-15,-19,3);
  gfx_color(0x9b6b3d);egg(-28,-2,25,24,.1);gfx_color(0xb98550);egg(-33,-7,12,12,0);
  // サンタ
  gfx_color(0xd8242f);egg(14,-4+sway*.4,20,24,0);gfx_color(0xffffff);bone(-4,8,32,8,5);gfx_color(0x2c2320);bone(-3,1,31,1,5);gfx_color(0xffd24a);bone(11,1,17,1,7);
  double w=-1.1+.45*sin(ph*2.2);gfx_color(0xd8242f);bone(2,-16,2+22*cos(w-1.1),-16+22*sin(w-.4),10);gfx_color(0xffffff);dot(2+23*cos(w-1.1),-16+23*sin(w-.4),5.5);gfx_color(0x2e8b57);dot(2+29*cos(w-1.1),-16+29*sin(w-.4),6);
  double hy=-38+sway;gfx_color(0xffdcc2);dot(17,hy,14);gfx_color(0xffffff);egg(19,hy+10,14,12,.1);dot(8,hy+6,6);dot(29,hy+7,6);gfx_color(0xffdcc2);egg(20,hy+1,10,7,0);
  gfx_color(0xffffff);egg(16,hy+6,6.5,3.6,-.25);egg(25,hy+6,6.5,3.6,.25);gfx_color(0xff9e8c);dot(21,hy+2.5,3.6);gfx_color(0x2a1c14);dot(16,hy-2,2);dot(26,hy-2,2);gfx_alpha(120);gfx_color(0xff8f7a);dot(12,hy+3,3);dot(29,hy+3,3);gfx_alpha(255);
  gfx_color(0xd8242f);{double p[]={3,hy-7,31,hy-7,24,hy-22,8,hy-30,-6,hy-27,-14,hy-18,-6,hy-19,2,hy-17};poly(p,8);}gfx_color(0xffffff);bone(3,hy-8,31,hy-8,7.5);dot(-15,hy-15+sway,5.5);
  // そり
  gfx_color(0xc21f2e);{double p[]={-62,-22,-52,-18,-46,4,34,6,42,-8,54,-14,62,-6,56,16,44,28,-44,28,-58,10};poly(p,11);}gfx_color(0xe8434f);{double p[]={-50,10,44,12,40,21,-42,21};poly(p,4);}gfx_color(0xf2c14e);curve(-63,-23,-53,-20,-46,3,4);bone(-46,3,34,5,4);curve(34,5,44,-14,62,-8,4);star(-4,17,7,.4);
  gfx_color(0x35a867);bone(38,-16,46,-3,9);gfx_color(0x2e8b57);dot(47,-3,6);}
static void banner(double x,double y,double s,double ph,const char*m){
  if(!m||!*m)return;gfx_font(26*s,F_BOLD);double w=gfx_textw(m)+36*s,h=44*s,x1=x-w;double p[124];int n=0;for(int i=0;i<=30;i++){double q=i/30.;p[n++]=x1+w*q;p[n++]=y-h/2+5*s*sin(ph+q*6)*(1-q);}for(int i=30;i>=0;i--){double q=i/30.;p[n++]=x1+w*q;p[n++]=y+h/2+5*s*sin(ph+q*6)*(1-q);}
  gfx_color(0xf2c14e);gfx_pen(2.5*s);gfx_line(x,y,x+46*s,y-6*s);gfx_color(0xfff6e4);gfx_poly(p,62);gfx_color(0xd8242f);p[122]=p[0];p[123]=p[1];gfx_pen(3*s);gfx_polyline(p,62);
  double at_=x1+18*s;for(const char*c=m;*c;){char b[5]={0};int k=1;while((c[k]&0xc0)==0x80&&k<4)k++;memcpy(b,c,k);c+=k;double q=(at_-x1)/w;gfx_color(0xb01824);gfx_text(at_,y-17*s+5*s*sin(ph+q*6)*(1-q),b);at_+=gfx_textw(b);}}
static void flakes(int n,double dt,int big){static int made;if(!made){made=1;for(int i=0;i<n;i++){Bit*b=add();b->x=rr(-.1*W,W*1.1);b->y=rr(-H*1.1,-10);b->r=(big?rr(2,7):rr(1.2,3.6))*U;b->vy=(22+b->r/U*rr(12,20))*U;b->vx=rr(-10,14)*U;b->a=rr(0,TURN);b->va=rr(-1.4,1.4);b->k=1;b->c=rnd()<.5;}}(void)dt;}
static void snowdraw(double fade){for(int i=0;i<nb;i++){Bit*b=bit+i;if(b->k!=1)continue;double x=b->x+sin(b->a*1.3+T)*8*U;gfx_alpha((int)(235*fade));gfx_color(b->c?0xffffff:0xd6eaff);if(b->r<4.4*U)gfx_disc(x,b->y,b->r);else{at(x,b->y,b->r/5,b->a);for(int k=0;k<3;k++){double t=k*PI/3,c=cos(t)*9,s=sin(t)*9;bone(-c,-s,c,s,1.5);for(int q=-1;q<=1;q+=2){double u=t+.5,v=t-.5;bone(q*c*.55,q*s*.55,q*(c*.55+cos(u)*4),q*(s*.55+sin(u)*4),1.2);bone(q*c*.55,q*s*.55,q*(c*.55+cos(v)*4),q*(s*.55+sin(v)*4),1.2);}}}}gfx_alpha(255);}
static const char*msg;
static void santa(double dt){
  double s=U*(W/U<520?.62:W/U<1000?.86:1.1),span=(msg?1500:760)*s,go=T/LEN,x=-120*s+(W+span+120*s)*go-0*s,ph=T*8;
  flakes(110,dt,0);move(dt,0);double f=lim(T*2)*lim((LEN-T)*1.2);snowdraw(f);
#define PATH(q) (H*.42-H*.13*sin(((q)/W)*PI)+7*s*sin((q)/(70*s)+T*1.2))
#define LEAN(q) ((PATH((q)+20*s)-PATH((q)-20*s))/(40*s))
  double sx=x-330*s,sy=PATH(sx);
  for(int k=0;k<2;k++){Bit*b=add();b->x=sx-50*s+rr(-14,14)*s;b->y=sy+30*s+rr(-8,14)*s;b->vx=rr(-60,-5)*s;b->vy=rr(-8,30)*s;b->r=rr(2.5,7)*s;b->life=rr(.6,1.7);b->a=rr(0,3);b->va=rr(-3,3);b->k=2;b->c=k?0xffe27a:0xfff7d6;}
  for(int i=0;i<nb;i++){Bit*b=bit+i;if(b->k!=2)continue;double q=1-b->age/b->life;gfx_alpha((int)(240*q));gfx_color(b->c);at(b->x,b->y,1,0);star(0,0,b->r*(.6+.4*q),b->a);}gfx_alpha(255);
  banner(sx-100*s,PATH(sx-100*s)+10*s,s,T*4,msg);
  // 手綱
  gfx_color(0x8c1a22);for(int k=0;k<2;k++){double dx=x-(k?0:150)*s,a=k?x-170*s:sx+50*s;at(0,0,1,0);curve(a,PATH(a)-4*s,(a+dx)/2,PATH((a+dx)/2)+10*s,dx,PATH(dx)-6*s,2.4*s);}
  sleigh(sx,sy,s,LEAN(sx),ph*.5);
  for(int k=0;k<3;k++){double dx=x-(260-k*112)*s+30*s;deer(dx,PATH(dx),s*.92,LEAN(dx),ph+k*1.1,k==2);}}
// ----- 絵 2: ガチョウの群れ -----
static void goose1(double x,double y,double s,double ph,double tilt){at(x,y,s,tilt);double f=sin(ph);gfx_color(0xc9d3dd);{double p[]={-8,-3,12,-3,-4,-34*f-4,-24,-42*f-2};poly(p,4);}gfx_color(0xffffff);egg(0,0,25,10,-.05);{double p[]={-20,-4,-40,-9,-38,1,-18,5};poly(p,4);}curve(18,-3,34,-6,42,-14,8);egg(46,-16,8.5,6.5,.1);gfx_color(0xf59a23);{double p[]={52,-19,64,-14,52,-11};poly(p,3);}bone(-20,6,-34,8,3);gfx_color(0x23262b);dot(47.5,-17.5,1.7);gfx_color(0xf2f6fa);{double p[]={-10,-2,14,-2,0,-38*f+2,-10,-52*f+4,-22,-46*f+2};poly(p,5);}gfx_color(0x8fa0b0);{double p[]={-10,-52*f+4,-22,-46*f+2,-17,-34*f+1};poly(p,3);}}
static void geese(double dt){(void)dt;double s=U*(W/U<520?.55:.8);for(int i=8;i>=0;i--){int row=(i+1)/2,side=i&1?1:-1;double x=-60*s+(W+760*s)*T/LEN-row*92*s,y=H*.42-H*.12*sin(T/LEN*PI)+side*row*36*s+5*s*sin(T*2+i);goose1(x,y,s*(1-.03*row),T*7.5-i*.7,-.05);}}
// ----- 絵 3: 桜 -----
static void sakura(double dt){static double due;for(due+=dt*(T<LEN-3.5?46:0);due>1;due--){Bit*b=add();b->x=rr(-.35*W,W);b->y=-14*U;b->r=rr(5,11)*U;b->vy=rr(75,135)*U*H/(480*U);b->vx=rr(35,95)*U;b->a=rr(0,TURN);b->va=rr(-2.4,2.4);b->k=3;b->c=(int[]){0xffc2d6,0xffd9e6,0xffaccb,0xfff0f5}[(int)rr(0,4)];}
  move(dt,0);for(int i=0;i<nb;i++){Bit*b=bit+i;if(b->y>H+20*U){bit[i--]=bit[--nb];continue;}double flat=.35+.65*fabs(sin(b->a*1.7+T*2)),r=b->r;at(b->x+sin(T*1.8+b->va*4)*16*U,b->y,1,b->a);gfx_color(b->c);gfx_alpha((int)(240*lim((LEN-T)*1.5)));double p[]={0,r,-r*.62*flat,r*.35,-r*.7*flat,-r*.35,-r*.3*flat,-r,0,-r*.72,r*.3*flat,-r,r*.7*flat,-r*.35,r*.62*flat,r*.35};poly(p,8);gfx_color(0xff8fb4);bone(0,r*.7,0,-r*.1,r*.09);}gfx_alpha(255);}
// ----- 絵 4: 花火 -----
static void hanabi(double dt){static double due;static int n;struct{double x,y;int c;}q;if(T>due&&T<LEN-2.2&&nb<900){due=T+rr(.45,.85);q.x=W*(.14+.72*fmod(.31+n*.382,1));q.y=H*rr(.18,.5);q.c=gfx_hsv(n*77%360,.62,1);n++;int k=W/U<520?90:130;for(int i=0;i<k;i++){double a=rr(0,TURN),v=sqrt(rnd())*rr(150,175)*U;Bit*b=add();b->x=q.x;b->y=q.y;b->vx=cos(a)*v;b->vy=sin(a)*v;b->life=rr(1.2,2);b->r=rr(1.5,3)*U;b->c=i%5?q.c:0xffffff;}}
  for(int i=0;i<nb;i++){bit[i].vx*=1-1.5*dt;bit[i].vy*=1-1.5*dt;}move(dt,55*U);for(int i=0;i<nb;i++){Bit*b=bit+i;double q=1-b->age/b->life;gfx_color(b->c);gfx_alpha((int)(110*q));gfx_pen(b->r*1.3);gfx_line(b->x,b->y,b->x-b->vx*.13,b->y-b->vy*.13);gfx_alpha((int)(255*q));gfx_disc(b->x,b->y,b->r);}gfx_alpha(255);}
// ----- 絵 5: 風船 -----
static void balloon(double dt){static int made;if(!made){made=1;for(int i=0;i<20;i++){Bit*b=add();b->x=W*(i+rr(.1,.9))/20;b->y=H+rr(50,H*.9);b->r=rr(20,34)*U*(W/U<520?.75:1);b->vy=-(H*2.25+140*U)/LEN*rr(.95,1.25);b->a=rr(0,TURN);b->c=gfx_hsv(i*137%360,.58,1);}}
  move(dt,0);for(int i=0;i<nb;i++){Bit*b=bit+i;double r=b->r,w=sin(T*1.5+b->a);at(b->x+w*12*U,b->y,r/20,w*.08);gfx_color(0xd8dde4);gfx_alpha(200);curve(0,24,-6*w,44,5*w,66,1.2);gfx_alpha(225);gfx_color(b->c);egg(0,0,19,23,0);{double p[]={-4,27,4,27,0,21};poly(p,3);}gfx_alpha(130);gfx_color(0xffffff);egg(-7,-9,4,7,.5);}gfx_alpha(255);}
// ----- 絵 6: 雪 -----
static void snow(double dt){flakes(230,dt,1);for(int i=0;i<nb;i++)if(bit[i].y>H+12*U&&T<LEN-4)bit[i].y=-12*U;move(dt,0);snowdraw(lim((LEN-T)*1.2));}
// ----- 自分の絵 -----
static int pic;
static void picture(double dt){(void)dt;double w=gfx_imgw(pic),h=gfx_imgh(pic),s=lim(H*.5/h),q=T/LEN;if(w*s>W*.6)s=W*.6/w;double x=-w*s/2+(W+w*s)*q;gfx_sprite(pic,x,H*.42-H*.1*sin(q*PI)+8*U*sin(T*3),s,4*sin(T*2.2));}
static const struct{const char*n;void(*f)(double);double len;const char*about;}S[]={{"santa",santa,9.5,"サンタとトナカイ"},{"geese",geese,7,"ガチョウの群れ"},{"sakura",sakura,9,"桜の花びら"},{"hanabi",hanabi,7.5,"花火"},{"balloon",balloon,8,"風船"},{"snow",snow,9,"雪"}};
#define NS 6
static int find(const char*s){for(int i=0;i<NS;i++)if(!strcasecmp(s,S[i].n))return i;return-1;}
static int ispic(const char*s){const char*d=strrchr(s,'.');return d&&(!strcasecmp(d,".png")||!strcasecmp(d,".jpg")||!strcasecmp(d,".jpeg")||!strcasecmp(d,".gif")||!strcasecmp(d,".webp"));}
// ----- 次の絵 ----- 前に見せた名前を /h0/SYS/fly.last に書いておき、その次を選ぶ
#define LAST "/h0/SYS/fly.last"
static char*list[512];static int nl;static void put(const char*s){if(nl<512)list[nl++]=strdup(s);}
static int cmp(const void*a,const void*b){return strcasecmp(*(char**)a,*(char**)b);}
static const char*next(int n,char**a){
  for(int i=0;i<n;i++){int f=find(a[i])>=0?-1:I_Open(a[i],129);if(f<0){put(a[i]);continue;}int from=nl;static Dirent e[64];int r;while((r=I_Read(f,e,sizeof e))>0)for(int k=0;k<r/64;k++)if(e[k].fd&&ispic(e[k].name)){char b[400];snprintf(b,400,"%s/%s",a[i],e[k].name);put(b);}I_Close(f);if(nl==from){fprintf(stderr,"fly: %s に、絵のファイル (png jpg gif webp) がありません\n",a[i]);exit(1);}qsort(list+from,nl-from,sizeof(char*),cmp);}
  if(!nl)for(int i=1;i<NS;i++)put(S[i].n);
  char was[400]="";int f=I_Open(LAST,1);if(f>=0){int r=I_Read(f,was,399);was[r>0?r:0]=0;if(strchr(was,10))*strchr(was,10)=0;I_Close(f);}int k=0;for(int i=0;i<nl;i++)if(!strcmp(list[i],was))k=(i+1)%nl;
  f=I_Create(LAST,2,0x0b);if(f==-E_CEF){I_Delete(LAST,0);f=I_Create(LAST,2,0x0b);}if(f>=0){I_Write(f,list[k],strlen(list[k]));I_Write(f,"\n",1);I_Close(f);}return list[k];}
static void usage(void){puts("fly 絵 [-m 言葉] [-t 秒]     端末の上を、数秒だけ絵が流れます\nfly -next [絵...]           呼ぶたびに、次の絵に入れ替わります\n絵は次の名前か、自分の絵のファイル (背景の透けた PNG など):");for(int i=0;i<NS;i++)printf("  %-9s%s\n",S[i].n,S[i].about);puts("-m の言葉は santa が引く旗に出ます。くわしくは help fly");}
int main(int ac,char**av){
  const char*name=0;char*rest[256];int n=0,nx=0;double sec=0;
  for(int i=1;i<ac;i++){if(!strcmp(av[i],"-next"))nx=1;else if(!strcmp(av[i],"-m")&&i+1<ac)msg=av[++i];else if(!strcmp(av[i],"-t")&&i+1<ac){sec=atof(av[++i]);if(sec<1||sec>60){fprintf(stderr,"fly: -t の秒は 1 から 60 です: %s\n",av[i]);return 1;}}else if(av[i][0]=='-'){fprintf(stderr,"fly: %s という指定はありません。使えるのは -next -m -t です\n",av[i]);return 1;}else if(n<256)rest[n++]=av[i];}
  if(nx)name=next(n,rest);else if(!n){usage();return 0;}else name=rest[0];
  int k=find(name);if(k<0){int f=I_Open(name,1);if(f<0){fprintf(stderr,"fly: %s という絵はありません\n  入っている絵:",name);for(int i=0;i<NS;i++)fprintf(stderr," %s",S[i].n);fputs("\n  自分の絵なら、ファイルの名前と場所を確かめてください\n",stderr);return 1;}I_Close(f);}
  int r=gfx_overlay();if(r<0)return 0;     // 端末の画面がない所 (試験など) では、何もしない
  W=gfx_width();H=gfx_height();U=gfx_unit();LEN=sec?sec:k<0?7:S[k].len;if(k==0&&msg&&!sec)LEN=13;
  if(k<0){pic=gfx_load(name);if(pic<=0){gfx_close();fprintf(stderr,"fly: %s は、絵として読めません (PNG、JPEG、GIF、WebP が使えます)\n",name);return 1;}}
  double was=gfx_time();while(T<LEN){double now=gfx_time(),dt=(now-was)/1000;was=now;if(dt>.05)dt=.05;T+=dt;gfx_clear(-1);if(k<0)picture(dt);else S[k].f(dt);gfx_show();}
  gfx_close();return 0;}
