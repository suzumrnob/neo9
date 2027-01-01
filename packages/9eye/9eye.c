// 9eye: 卵の殻から半分出た竜の子「キュー」が、マウスのほうを向く。目は動かず、体ごと向き直る
//   9eye        窓を開く (Esc か × で閉じる)
//   cc 9eye.c -lGL -o 9eye
// 形は式で決まっていて、GPU が 1 点ずつ描く。描くのは向きが変わる間だけで、止まっているときは眠っている
#include <GLES3/gl3.h>
#include <gfx.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define N 320            // 窓の大きさ

static const char *VS = "#version 300 es\nin vec2 a;void main(){gl_Position=vec4(a,0,1);}";
static const char *FS = "#version 300 es\n"
"precision highp float;uniform vec2 look;out vec4 O;\n"     // look: 左右と上下の向き (ラジアン)
"const float TAU=6.2831853,TILT=.12;\n"
"float sm(float a,float b,float k){float h=clamp(.5+.5*(b-a)/k,0.,1.);return mix(b,a,h)-k*h*(1.-h);}\n"
"float el(vec3 p,vec3 r){float a=length(p/r),b=length(p/(r*r));return a*(a-1.)/max(b,1e-4);}\n"
"float cap(vec3 p,vec3 a,vec3 b,float r,float s){vec3 q=p-a,d=b-a;float h=clamp(dot(q,d)/dot(d,d),0.,1.);return length(q-d*h)-mix(r,s,h);}\n"
"mat2 rt(float a){float c=cos(a),s=sin(a);return mat2(c,-s,s,c);}\n"
"vec2 U(vec2 a,vec2 b){return a.x<b.x?a:b;}\n"
"float zig(vec3 p,float n){float a=atan(p.x,p.z)/TAU*n;return abs(fract(a)-.5)*2.;}\n"
// 殻: 中が空の卵を、ぎざぎざに切る。up=1 は帽子、-1 は下の殻
"float shell(vec3 p,vec3 r,float y,float up,float n,float z){float d=abs(el(p,r))-.025;return max(d,up*(y+z*(zig(p,n)-.5)-p.y)*.75);}\n"
"float wing(vec3 p){p.x=abs(p.x);p-=vec3(.2,0,0);p.xz=rt(-.45)*p.xz;float d=el(p-vec3(.3,.16,0),vec3(.32,.2,.05));d=min(d,cap(p,vec3(0),vec3(.56,.4,0),.05,.03));d=max(d,-(length(p.xy-vec2(.55,-.03))-.15));return max(d,-(length(p.xy-vec2(.26,-.12))-.14));}\n"
"vec2 face(vec3 p,vec3 e,vec3 r){vec3 q=vec3(abs(p.x)-e.x,p.y-e.y,p.z-e.z);return U(vec2(el(q,r),5.),vec2(length(vec3(p.x-sign(p.x)*e.x+.025,p.y-e.y-.045,p.z-e.z-r.z*.8))-.03,6.));}\n"
// 材料: 1 体 2 殻 3 金 5 目 6 目の光。kyu は向きを変える体、arm は殻のふちに置いた手、egg は下の殻と足
"vec2 kyu(vec3 p){float h=sm(el(p-vec3(0,.34,.02),vec3(.6,.52,.54)),el(p-vec3(0,.2,.4),vec3(.33,.19,.22)),.15);\n"
" float b=el(p-vec3(0,-.34,0),vec3(.6,.55,.58));vec3 q=vec3(abs(p.x),p.yz);float d1=sm(h,b,.08);\n"
" vec2 d=vec2(d1,1.);float g=cap(q,vec3(.4,.66,-.06),vec3(.62,.96,-.16),.12,.025);g=min(g,wing(p-vec3(0,.12,-.6)));g=min(g,cap(p,vec3(0,.36,-.48),vec3(0,.46,-.7),.1,.015));\n"
" d=U(d,vec2(g,3.));d=U(d,vec2(shell(p-vec3(0,.38,0),vec3(.63,.6,.58),.4,1.,9.,.12),2.));return U(d,face(p,vec3(.23,.38,.48),vec3(.075,.105,.06)));}\n"
"vec2 egg(vec3 p){vec3 q=vec3(abs(p.x),p.yz);return U(vec2(shell(p-vec3(0,-.3,0),vec3(.74,.68,.72),.2,-1.,9.,.18),2.),vec2(el(q-vec3(.27,-.95,.22),vec3(.18,.08,.28)),3.));}\n"
"float arm(vec3 p){return cap(vec3(abs(p.x),p.yz),vec3(.5,.0,.3),vec3(.36,-.05,.64),.1,.09);}\n"
"vec3 inE(vec3 p){p.yz=rt(TILT)*p.yz;p.xz=rt(look.x*.35)*p.xz;return p;}\n"
"vec3 inK(vec3 p){p.yz=rt(TILT)*p.yz;p.xz=rt(look.x)*p.xz;p.y+=.25;p.yz=rt(look.y)*p.yz;p.y-=.25;return p;}\n"
"vec3 inA(vec3 p){p.yz=rt(TILT)*p.yz;p.xz=rt(look.x)*p.xz;return p;}\n"
"vec2 M(vec3 p){return U(U(kyu(inK(p)),vec2(arm(inA(p)),1.)),egg(inE(p)));}\n"
"vec3 eggc(vec3 p){float a=atan(p.x,p.z);vec2 u=vec2(a*2.2,p.y*3.4),g=floor(u),f=fract(u)-.5;float r=fract(sin(dot(g,vec2(12.98,78.2)))*43758.5);return r>.52&&length(f+vec2(r-.75,.3-r*.4))<.12+.12*r?vec3(.89,.75,.35):vec3(1.,.97,.89);}\n"
"vec3 col(vec3 w,float m){bool e=egg(inE(w)).x<kyu(inK(w)).x;vec3 p=e?inE(w):inK(w);if(m<1.5&&arm(inA(w))<.01){p=inA(w);p.z=0.;}\n"
" if(m<1.5){vec3 c=mix(vec3(.55,.64,.24),vec3(.80,.85,.46),clamp(p.y*.45+.55,0.,1.));if(p.z>.4&&p.y>-.02){float s=abs(p.y-(.13+p.x*p.x*1.6));if(abs(p.x)<.17&&s<.017)c=vec3(.29,.34,.15);\n"
"  c=mix(c,vec3(.94,.54,.42),.55*(1.-smoothstep(.06,.11,length(vec2(abs(p.x)-.42,(p.y-.22)*1.5)))));if(length(vec2(abs(p.x)-.09,p.y-.29))<.02)c=vec3(.29,.34,.15);}return c;}\n"
" if(m<2.5)return eggc(p);if(m<3.5)return mix(vec3(.80,.57,.12),vec3(.98,.82,.42),clamp(p.y*.5+.6,0.,1.));return m<5.5?vec3(.17,.2,.1):vec3(1.);}\n"
// 太陽は左上の手前。ある場所から太陽のほうへ進んで、キューに当たれば影。地面の影は、中の詰まった形で見て、ふちをぼかす
"const vec3 SUN=vec3(-.50,.79,.36);\n"
"float solid(vec3 p){vec3 q=inK(p);return min(el(inE(p)-vec3(0,-.3,0),vec3(.765,.705,.745)),el(q-vec3(0,.38,0),vec3(.65,.62,.6)));}\n"
"float shade(vec3 g,bool floor_){float b=dot(g,SUN),q=b*b-dot(g,g)+1.72;if(q<0.)return 0.;q=sqrt(q);float t=max(.03,-b-q),z=-b+q,s=1.,k=floor_?5.:22.;\n"
" for(int i=0;i<40&&t<z;i++){vec3 p=g+SUN*t;float h=M(p).x;if(floor_)h=min(h,solid(p));s=min(s,(floor_?.5:0.)+k*h/(t+(floor_?.3:0.)));if(s<.02)break;t+=clamp(h*.7,.015,.12);}s=clamp(s,0.,1.);return 1.-s*s*(3.-2.*s);}\n"
"void main(){vec2 uv=gl_FragCoord.xy/160.-1.;vec3 o=mix(vec3(.50,.70,.92),vec3(.81,.89,.98),uv.y*.5+.5);\n"
" vec3 ro=vec3(0,.0,5.4),rd=normalize(vec3(uv*.245,-1.));\n"
" float gy=-1.12,tg=(gy-ro.y)/rd.y;if(tg>0.){vec3 g=ro+rd*tg;float s=max(.42*shade(g,true),.30*(1.-smoothstep(.2,.75,length(g.xz*vec2(1.,.9)))));o=mix(o,vec3(.1,.2,.35),s);}\n"
// キューを包む玉に当たらない所は、計算しない
" float b=dot(ro,rd),q=b*b-dot(ro,ro)+1.72;if(q>0.){q=sqrt(q);float t=-b-q,z=-b+q,mn=1.;vec2 h=vec2(1.,0.);bool hit=false;\n"
"  for(int i=0;i<90&&t<z;i++){h=M(ro+rd*t);if(h.x<.002){hit=true;break;}mn=min(mn,h.x);t+=h.x*.8;}\n"
"  if(hit){vec3 p=ro+rd*t;vec2 e=vec2(.0025,0);vec3 n=normalize(vec3(M(p+e.xyy).x-M(p-e.xyy).x,M(p+e.yxy).x-M(p-e.yxy).x,M(p+e.yyx).x-M(p-e.yyx).x)),L=SUN;\n"
"   float ao=clamp(M(p+n*.12).x/.12,0.,1.),l=dot(n,L),lit=smoothstep(-.15,.35,l);if(l>0.)lit*=1.-.85*shade(p+n*.03,false);float s=(.70+.30*lit)*(.90+.10*ao);vec3 c=col(p,h.y)*s;c+=.16*pow(max(dot(reflect(rd,n),L),0.),24.);o=mix(vec3(.29,.34,.15),c,smoothstep(.12,.34,dot(n,-rd)));}\n"
"  else if(mn<.022)o=vec3(.29,.34,.15);}\n"
" O=vec4(o,1.);}";

static void stop(const char *what) { fprintf(stderr, "9eye: %s\n  ブラウザーの設定で GPU (ハードウェア アクセラレーション) を入れて、もう一度試してください\n", what); exit(1); }
static GLuint shader(GLenum type, const char *src) { GLuint s = glCreateShader(type); int ok; glShaderSource(s, 1, &src, 0); glCompileShader(s); glGetShaderiv(s, GL_COMPILE_STATUS, &ok); if (!ok) { char log[1000]; glGetShaderInfoLog(s, 1000, 0, log); fprintf(stderr, "%s\n", log); stop("キューの絵を作れませんでした"); } return s; }

int main(int argc, char **argv) {
    if (argc > 1) { puts("使い方: 9eye    キューが、マウスのほうを向きます。Esc か × で閉じます"); return strcmp(argv[1], "-h") && strcmp(argv[1], "-?"); }
    gfx_open("9eye", N, N);
    if (gfx_gl(0) < 0) stop("3D を描けませんでした");
    GLuint p = glCreateProgram(), b; glAttachShader(p, shader(GL_VERTEX_SHADER, VS)); glAttachShader(p, shader(GL_FRAGMENT_SHADER, FS)); glBindAttribLocation(p, 0, "a"); glLinkProgram(p);
    int ok; glGetProgramiv(p, GL_LINK_STATUS, &ok); if (!ok) stop("キューの絵を作れませんでした");
    static const float tri[] = { -1, -1, 3, -1, -1, 3 };
    glUseProgram(p); glGenBuffers(1, &b); glBindBuffer(GL_ARRAY_BUFFER, b); glBufferData(GL_ARRAY_BUFFER, sizeof tri, tri, GL_STATIC_DRAW); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, GL_FLOAT, 0, 0, 0);
    gfx_fps(20);   // 1 秒に 20 コマまで
    int look = glGetUniformLocation(p, "look");
    double x = 0, y = 0, tx = 0, ty = 0, last = 0; int first = 1;     // 今の向きと、向きたいほう
    for (;;) {
        GEvent e; int still = !first && fabs(tx - x) + fabs(ty - y) < .004;
        while (still ? gfx_wait(&e) : gfx_event(&e)) {
            if (e.type == EV_KEY && e.a == K_ESC) { gfx_close(); return 0; }
            if (e.type == EV_MOVE || e.type == EV_DOWN) {
                // 顔は窓の中ほど、少し上。マウスは、そこから窓 1 つ分ほど手前にあることにする
                double dx = e.a - N * .5, dy = e.b - N * .40;
                tx = -atan(dx / (N * .55)); ty = atan(dy / (N * .8)); if (ty > .3) ty = .3; if (ty < -.55) ty = -.55;
                if (still) { last = gfx_time(); still = 0; }
            }
        }
        double now = gfx_time(), k = first ? 1 : 1 - exp(-(now - last > 100 ? 100 : now - last) / 90); last = now;
        x += (tx - x) * k; y += (ty - y) * k; if (fabs(tx - x) + fabs(ty - y) < .004) x = tx, y = ty;
        glUniform2f(look, x, y); glDrawArrays(GL_TRIANGLES, 0, 3); gfx_show(); first = 0;
    }
}
