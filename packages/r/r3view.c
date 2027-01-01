// r3view: 3 次元のグラフの窓。  r3view [-d] ファイル   (-d は、読んだら消す)
// 引っぱると回り、ホイールで近づく。Home か 0 で始めの向き、Esc か q か × で閉じる
#include <g3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
typedef struct{int kind,color,nx,ny;double*x,*y,*z;int mesh;}Layer;    // kind 1 面 2 点
static Layer L[16];static int nl;
static char title[80],lab[3][40];
static double lo[3]={INFINITY,INFINITY,INFINITY},hi[3]={-INFINITY,-INFINITY,-INFINITY},step[3];
static const double H=.7;                                              // 箱の高さの半分 (横と奥は 1)
static double at(int a,double v){double t=(v-lo[a])/(hi[a]-lo[a])*2-1;return a==2?t*H:a==1?-t:t;}
static void see(int a,const double*v,int n){for(int i=0;i<n;i++)if(isfinite(v[i])){if(v[i]<lo[a])lo[a]=v[i];if(v[i]>hi[a])hi[a]=v[i];}}
// 目もりを 1 2 5 の切りのよい幅にし、箱をそこまで広げる
static void nice(int a){if(!(hi[a]>=lo[a]))lo[a]=0,hi[a]=1;if(hi[a]==lo[a])lo[a]-=.5,hi[a]+=.5;double r=(hi[a]-lo[a])/5,p=pow(10,floor(log10(r))),f=r/p;step[a]=p*(f<1.5?1:f<3.5?2:f<7.5?5:10);lo[a]=floor(lo[a]/step[a]+1e-9)*step[a];hi[a]=ceil(hi[a]/step[a]-1e-9)*step[a];}
static int mix(double t){static const int c[]={0x3b2a78,0x2f6b9a,0x22a088,0x86c94a,0xf6d743};if(t<0)t=0;if(t>1)t=1;t*=4;int i=t>=4?3:(int)t;double f=t-i;int r=0;for(int s=16;s>=0;s-=8)r|=(int)((c[i]>>s&255)*(1-f)+(c[i+1]>>s&255)*f)<<s;return r;}
static double*rd(FILE*f,int n){double*p=malloc((n+1)*sizeof*p);if(!p||(int)fread(p,8,n,f)!=n)return 0;return p;}
static int load(const char*name){FILE*f=fopen(name,"rb");char m[4];if(!f)return 0;if(fread(m,1,4,f)!=4||memcmp(m,"R3D1",4)||fread(title,1,80,f)!=80||fread(lab,1,120,f)!=120)return 0;int h[4];
    while(nl<16&&fread(h,4,4,f)==4){Layer*l=L+nl++;l->kind=h[0];l->color=h[1];l->nx=h[2];l->ny=h[3];int s=h[0]==1;if(!(l->x=rd(f,h[2]))||!(l->y=rd(f,s?h[3]:h[2]))||!(l->z=rd(f,s?h[2]*h[3]:h[2])))return 0;see(0,l->x,h[2]);see(1,l->y,s?h[3]:h[2]);see(2,l->z,s?h[2]*h[3]:h[2]);}
    fclose(f);return nl;}
static void label(double x,double y,double z,const char*s,int bold){double a=g3_screenx(x,y,z),b=g3_screeny(x,y,z);if(a<-9999)return;gfx_font(bold?15:13,bold?F_BOLD:0);gfx_color(bold?0x222222:0x555555);gfx_text(a-gfx_textw(s)/2,b-8,s);}
static void num(char*s,double v,double st){if(fabs(v)<st*1e-6)v=0;sprintf(s,"%.6g",v);}
int main(int ac,char**av){
    if(ac<2){fputs("使い方: r3view ファイル\n",stderr);return 1;}
    const char*f=av[ac-1];int ok=load(f);if(ac>2)remove(f);if(!ok){fputs("r3view: 3 次元のグラフとして読めませんでした\n",stderr);return 1;}
    for(int a=0;a<3;a++)nice(a);
    g3_open(title[0]?title:"R の 3 次元グラフ",720,560);g3_sky(0xffffff,0xffffff);g3_shadow(0);g3_sun(.4,1,.6,0xffffff);g3_ambient(0xb0b0b8);g3_fov(32);
    // 高さの色。目もりの高さに、細い等高線を入れる
    int map=gfx_image(1024,4);gfx_target(map);gfx_smooth(0);for(int i=0;i<1024;i++){gfx_color(mix(i/1023.));gfx_bar(i,0,1,4);}
    for(double v=lo[2]+step[2]/2;v<hi[2];v+=step[2]/2){gfx_color(0x303030);gfx_alpha(110);gfx_bar((v-lo[2])/(hi[2]-lo[2])*1023-1,0,3,4);}gfx_alpha(255);gfx_smooth(1);gfx_target(0);
    int big=0;for(Layer*l=L;l<L+nl;l++)if(l->kind==1){l->mesh=g3_mesh(0);int nx=l->nx,ny=l->ny;
        for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){double z=l->z[i+nx*j];g3_vert(at(0,l->x[i]),at(2,isfinite(z)?z:lo[2]),at(1,l->y[j]),(z-lo[2])/(hi[2]-lo[2])*.998+.001,.5);}
        #define Z(i,j) isfinite(l->z[(i)+nx*(j)])
        for(int j=0;j+1<ny;j++)for(int i=0;i+1<nx;i++){int a=i+nx*j;if(Z(i,j)&&Z(i+1,j)&&Z(i,j+1)&&Z(i+1,j+1))g3_face(a,a+1,a+nx),g3_face(a+1,a+nx+1,a+nx);}
    }else big+=l->nx;
    double R=big>2000?.012:big>300?.018:.028,yaw=-35,pitch=24,dist=5.6;int mx=0,my=0,drag=0,warm=3;
    for(;;){
        double a=yaw*M_PI/180,b=pitch*M_PI/180;g3_camera(dist*cos(b)*sin(a),-.08+dist*sin(b),dist*cos(b)*cos(a),0,-.08,0);
        double bx=sin(a)>0?-1:1,bz=cos(a)>0?-1:1;char s[40];
        // 箱: 床と、奥の 2 枚の壁の目もり線
        g3_glow(1);g3_shine(0);g3_texture(0);g3_color(0xc9c9cf);const double T=.004;
        for(double v=lo[0];v<hi[0]+step[0]/2;v+=step[0]){double x=at(0,v);g3_line(x,-H,-1,x,-H,1,T);g3_line(x,-H,bz,x,H,bz,T);}
        for(double v=lo[1];v<hi[1]+step[1]/2;v+=step[1]){double z=at(1,v);g3_line(-1,-H,z,1,-H,z,T);g3_line(bx,-H,z,bx,H,z,T);}
        for(double v=lo[2];v<hi[2]+step[2]/2;v+=step[2]){double y=at(2,v);g3_line(-1,y,bz,1,y,bz,T);g3_line(bx,y,-1,bx,y,1,T);}
        g3_color(0x777777);g3_line(-1,-H,-bz,1,-H,-bz,T*1.6);g3_line(-bx,-H,-1,-bx,-H,1,T*1.6);
        int left=g3_screenx(bx,0,-bz)<g3_screenx(-bx,0,bz);double zx=left?bx:-bx,zz=left?-bz:bz;g3_line(zx,-H,zz,zx,H,zz,T*1.6);
        g3_glow(0);
        for(Layer*l=L;l<L+nl;l++)if(l->kind==1){g3_color(0xffffff);g3_shine(.15);if(big)g3_alpha(190);g3_texture(map);g3_draw(l->mesh);g3_texture(0);g3_alpha(255);}   // 点と重ねたときは、裏の点も見えるように
            else{g3_shine(.3);for(int i=0;i<l->nx;i++)if(isfinite(l->x[i])&&isfinite(l->y[i])&&isfinite(l->z[i])){g3_color(l->color<0?mix((l->z[i]-lo[2])/(hi[2]-lo[2])):l->color);g3_ball(at(0,l->x[i]),at(2,l->z[i]),at(1,l->y[i]),R);}}
        gfx_clear(-1);
        for(double v=lo[0];v<hi[0]+step[0]/2;v+=step[0]){num(s,v,step[0]);label(at(0,v),-H-.04,-bz*1.13,s,0);}
        for(double v=lo[1];v<hi[1]+step[1]/2;v+=step[1]){num(s,v,step[1]);label(-bx*1.13,-H-.04,at(1,v),s,0);}
        for(double v=lo[2];v<hi[2]+step[2]/2;v+=step[2]){num(s,v,step[2]);label(zx*1.1,at(2,v),zz*1.1,s,0);}
        label(0,-H-.1,-bz*1.36,lab[0],1);label(-bx*1.36,-H-.1,0,lab[1],1);label(zx*1.12,H+.16,zz*1.12,lab[2],1);
        if(title[0]){gfx_font(18,F_BOLD);gfx_color(0x222222);gfx_text(360-gfx_textw(title)/2,10,title);}
        g3_show();if(warm-->0)continue;
        GEvent e;gfx_wait(&e);do{                                       // 動かさない間は描かない
            if(e.type==EV_KEY&&(e.a==K_ESC||e.a=='Q')){gfx_close();return 0;}
            if(e.type==EV_KEY&&(e.a==36||e.a=='0'))yaw=-35,pitch=24,dist=5.6;
            if(e.type==EV_KEY){if(e.a==K_LEFT)yaw-=5;if(e.a==K_RIGHT)yaw+=5;if(e.a==K_UP)pitch+=5;if(e.a==K_DOWN)pitch-=5;}
            if(e.type==EV_DOWN)drag=1,mx=e.a,my=e.b;if(e.type==EV_UP)drag=0;
            if(e.type==EV_MOVE&&drag)yaw-=(e.a-mx)*.4,pitch+=(e.b-my)*.3,mx=e.a,my=e.b;
            if(e.type==EV_WHEEL)dist=fmin(12,fmax(3,dist*(e.c>0?1.1:.9)));
        }while(gfx_event(&e));
        pitch=fmin(89,fmax(2,pitch));
    }
}
