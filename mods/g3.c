// g3: やさしい 3D の副プログラム。使い方は DEFS/g3.h
// 描く形は、種類ごとにまとめて覚えておき、g3_show のときに 1 種類 1 回の命令で GPU に渡す。同じ形なら 10 万個でも速い
#define GFX_IMPL
#include "g3.h"
#include <GLES3/gl3.h>
#include "gl_auto.h"
#define API(r,n,a) EXPORT(#n) r q_##n a
static void fail(int e,const char*s){char m[80];int k=0;while(*s&&k<60)m[k++]=*s++;if(e){const char*t=": ERROR #";while(*t)m[k++]=*t++;m[k++]='0'+e/100;m[k++]='0'+e/10%10;m[k++]='0'+e%10;}m[k++]='\n';I_Write(2,m,k);F_Exit((e?e:1)|0x100);}
#define T_(r,n,a,c) r(*n)a;
typedef struct{GL_FUNCS(T_)}GlApi;static const GlApi*GL;static const GfxApi*G;
#define gl(x) (GL->gl##x)
typedef float f32;
static void*get(u32 n){static char*top,*end;n=(n+15)&~15;if(n>(u32)(end-top)){u32 pg=(n+0xfffff)>>16;long a=__builtin_wasm_memory_grow(0,pg);if(a<0)fail(E_MemFul,"g3");if((char*)(a<<16)!=end)top=(char*)(a<<16);end=(char*)((a+pg)<<16);}char*r=top;top+=n;return r;}
// 倍々に伸びる場所。古いものは捨てる (合計しても倍まで)
#define GROW(p,n,cap,T) if((n)>=(cap)){int c_=(cap)?(cap)*2:256;while(c_<=(n))c_*=2;T*q_=get(c_*sizeof(T));if(cap)__builtin_memcpy(q_,p,(cap)*sizeof(T));p=q_;cap=c_;}
#define SQ(x) ((f32)__builtin_sqrtf(x))
#define RAD (3.14159265358979/180)
static f32 clamp1(double v){return v<0?0:v>1?1:v;}
// ----- 形 -----
typedef struct{f32 p[3],n[3],u[2];}Vt;
typedef struct{f32 m[12];u32 col,mat;}In;                        // 1 個分: 向きと場所 (3 行)、色、材質
typedef struct Batch{int mesh,tex;In*v;int n,cap;struct Batch*next;int at;}Batch;
typedef struct{Vt*v;int nv,cv;u32*x;int nx,cx;u32 vao,vb,xb;int dirty,cnt;f32 r;Batch*b;}Mesh;
static Mesh ms[1024];static int nm=1;
static int edit;
static int newmesh(void){if(nm>=1024)fail(E_MemFul,"g3: too many shapes");return nm++;}
static int vadd(Mesh*m,f32 x,f32 y,f32 z,f32 a,f32 b,f32 c,f32 u,f32 v){GROW(m->v,m->nv,m->cv,Vt)Vt*t=m->v+m->nv;*t=(Vt){{x,y,z},{a,b,c},{u,v}};m->dirty=1;return m->nv++;}
static void tadd(Mesh*m,int a,int b,int c){GROW(m->x,m->nx+3,m->cx,u32)m->x[m->nx++]=a;m->x[m->nx++]=b;m->x[m->nx++]=c;m->dirty=1;}
static void normals(Mesh*m){int need=0;for(int i=0;i<m->nv&&!need;i++){f32*n=m->v[i].n;need=n[0]==0&&n[1]==0&&n[2]==0;}if(!need)return;
  for(int i=0;i<m->nx;i+=3){Vt*a=m->v+m->x[i],*b=m->v+m->x[i+1],*c=m->v+m->x[i+2];f32 e[3],f[3],n[3];for(int k=0;k<3;k++)e[k]=b->p[k]-a->p[k],f[k]=c->p[k]-a->p[k];n[0]=e[1]*f[2]-e[2]*f[1];n[1]=e[2]*f[0]-e[0]*f[2];n[2]=e[0]*f[1]-e[1]*f[0];for(int k=0;k<3;k++)a->n[k]+=n[k],b->n[k]+=n[k],c->n[k]+=n[k];}
  for(int i=0;i<m->nv;i++){f32*n=m->v[i].n,l=SQ(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);if(l>0)for(int k=0;k<3;k++)n[k]/=l;else n[1]=1;}}
static u32 ibuf;
static void sync(Mesh*m){if(!m->dirty)return;m->dirty=0;normals(m);f32 r=0;for(int i=0;i<m->nv;i++){f32*p=m->v[i].p,d=p[0]*p[0]+p[1]*p[1]+p[2]*p[2];if(d>r)r=d;}m->r=SQ(r);if(!m->vao){gl(GenVertexArrays)(1,&m->vao);gl(GenBuffers)(1,&m->vb);gl(GenBuffers)(1,&m->xb);
  gl(BindVertexArray)(m->vao);gl(BindBuffer)(GL_ARRAY_BUFFER,m->vb);gl(BindBuffer)(GL_ELEMENT_ARRAY_BUFFER,m->xb);for(int i=0;i<3;i++){gl(EnableVertexAttribArray)(i);gl(VertexAttribPointer)(i,i<2?3:2,GL_FLOAT,0,32,(void*)(long)(i*12));}for(int i=3;i<8;i++){gl(EnableVertexAttribArray)(i);gl(VertexAttribDivisor)(i,1);}}
  gl(BindVertexArray)(m->vao);gl(BindBuffer)(GL_ARRAY_BUFFER,m->vb);gl(BufferData)(GL_ARRAY_BUFFER,m->nv*32,m->v,GL_STATIC_DRAW);gl(BufferData)(GL_ELEMENT_ARRAY_BUFFER,m->nx*4,m->x,GL_STATIC_DRAW);m->cnt=m->nx;}
enum{M_BOX=1,M_BALL,M_BALL2,M_TUBE,M_CONE,M_FLOOR};
static void grid(Mesh*m,int a,int b,int base){for(int j=0;j<b;j++)for(int i=0;i<a;i++){int k=base+j*(a+1)+i;tadd(m,k,k+a+1,k+1);tadd(m,k+1,k+a+1,k+a+2);}}
static void disk_(Mesh*m,int n,f32 y,int up){int c=vadd(m,0,y,0,0,up,0,.5,.5);for(int i=0;i<=n;i++){f32 a=i*2*180*RAD/n,x=cos(a),z=sin(a);vadd(m,x,y,z,0,up,0,.5f+x/2,.5f-z/2);}for(int i=0;i<n;i++)up>0?tadd(m,c,c+i+2,c+i+1):tadd(m,c,c+i+1,c+i+2);}
static void mkball(Mesh*m,int a,int b){for(int j=0;j<=b;j++)for(int i=0;i<=a;i++){f32 t=j*180*RAD/b,u=i*360*RAD/a,s=sin(t),x=-cos(u)*s,y=cos(t),z=sin(u)*s;vadd(m,x,y,z,x,y,z,(f32)i/a,(f32)j/b);}grid(m,a,b,0);}
static void prims(void){for(int i=0;i<6;i++)newmesh();Mesh*m=ms+M_BOX;
  for(int f=0;f<6;f++){static const f32 N[6][9]={{0,0,1,1,0,0,0,1,0},{0,0,-1,-1,0,0,0,1,0},{1,0,0,0,0,-1,0,1,0},{-1,0,0,0,0,1,0,1,0},{0,1,0,1,0,0,0,0,-1},{0,-1,0,1,0,0,0,0,1}};const f32*n=N[f],*u=n+3,*v=n+6;int k=m->nv;for(int q=0;q<4;q++){f32 s=q==1||q==2?.5f:-.5f,t=q>1?.5f:-.5f;vadd(m,n[0]*.5f+u[0]*s+v[0]*t,n[1]*.5f+u[1]*s+v[1]*t,n[2]*.5f+u[2]*s+v[2]*t,n[0],n[1],n[2],s+.5f,.5f-t);}tadd(m,k,k+1,k+2);tadd(m,k,k+2,k+3);}
  mkball(ms+M_BALL,48,24);mkball(ms+M_BALL2,14,8);
  m=ms+M_TUBE;for(int j=0;j<2;j++)for(int i=0;i<=40;i++){f32 a=i*9*RAD,x=cos(a),z=sin(a);vadd(m,x,.5f-j,z,x,0,z,1-i/40.f,j);}for(int i=0;i<40;i++){tadd(m,i,i+1,i+41);tadd(m,i+1,i+42,i+41);}disk_(m,40,.5,1);disk_(m,40,-.5,-1);
  m=ms+M_CONE;for(int j=0;j<2;j++)for(int i=0;i<=40;i++){f32 a=i*9*RAD,x=cos(a),z=sin(a),r=j;vadd(m,x*r,.5f-j,z*r,x*.894f,.447f,z*.894f,1-i/40.f,j);}for(int i=0;i<40;i++)tadd(m,i,i+42,i+41);disk_(m,40,-.5,-1);
  m=ms+M_FLOOR;for(int i=0;i<4;i++)vadd(m,i==1||i==2?.5:-.5,0,i<2?.5:-.5,0,1,0,i==1||i==2,i<2);tadd(m,0,1,2);tadd(m,0,2,3);}
// ----- 状態 -----
static f32 st[64][12],*M=st[0];static int sp;static const f32 ID[12]={1,0,0,0,0,1,0,0,0,0,1,0};
static f32 eye[3]={0,3,8},tgt[3],fv=50,sund[3]={.45,.8,.4},sunc[3]={1,.96,.88},amb[3]={.32,.36,.44},skt[3],skb[3],fogc[3],fog0,fog1,lamps[8][8];static int nl,shad=1,ctex;static u32 ccol=0xffffffff;static int cal=255;static f32 shi,glo,til=1;
static f32 bmin[3],bmax[3];static int any;
static void lin(int c,f32*o){for(int i=0;i<3;i++){f32 v=(c>>(16-i*8)&255)/255.f;o[i]=v*v*(v*.3053f+.6822f)+v*.0125f;}}
static In*slot(int mesh,int tex){Mesh*m=ms+mesh;Batch*b=m->b;while(b&&b->tex!=tex)b=b->next;if(!b){b=get(sizeof*b);__builtin_memset(b,0,sizeof*b);b->mesh=mesh;b->tex=tex;b->next=m->b;m->b=b;}GROW(b->v,b->n,b->cap,In)return b->v+b->n++;}
static struct Tr{f32 d;int mesh,tex;In i;}*tr;static int ntr,ctr;
static void add(int mesh,const f32*o){Mesh*m=ms+mesh;if(m->dirty)sync(m);In v;const f32*a=M;for(int r=0;r<3;r++,a+=4)for(int c=0;c<4;c++)v.m[r*4+c]=a[0]*o[c]+a[1]*o[4+c]+a[2]*o[8+c]+(c==3?a[3]:0);
  v.col=(ccol&0xffffff)|(u32)cal<<24;v.mat=(u32)(shi*255)|(u32)(glo*255)<<8|(u32)(til*64)<<16;
  if(mesh!=M_FLOOR)for(int r=0;r<3;r++){f32*q=v.m+r*4,e=(__builtin_fabsf(q[0])+__builtin_fabsf(q[1])+__builtin_fabsf(q[2]))*m->r,l=q[3]-e,h=q[3]+e;if(!any||l<bmin[r])bmin[r]=l;if(!any||h>bmax[r])bmax[r]=h;if(r==2)any=1;}
  if(cal<255){GROW(tr,ntr,ctr,struct Tr)struct Tr*t=tr+ntr++;f32 x=v.m[3]-eye[0],y=v.m[7]-eye[1],z=v.m[11]-eye[2];t->d=x*x+y*y+z*z;t->mesh=mesh;t->tex=ctex;t->i=v;}else*slot(mesh,ctex)=v;}
static void at(int k,double x,double y,double z,double a,double b,double c){f32 o[12]={a,0,0,x,0,b,0,y,0,0,c,z};add(k,o);}
API(void,push,(void)){if(sp<63){__builtin_memcpy(st[sp+1],st[sp],48);M=st[++sp];}}API(void,pop,(void)){if(sp)M=st[--sp];}API(void,home,(void)){__builtin_memcpy(M,ID,48);}
API(void,move,(double x,double y,double z)){for(int r=0;r<3;r++){f32*a=M+r*4;a[3]+=a[0]*x+a[1]*y+a[2]*z;}}API(void,scale,(double x,double y,double z)){for(int r=0;r<3;r++){f32*a=M+r*4;a[0]*=x;a[1]*=y;a[2]*=z;}}
API(void,turn,(double d,double x,double y,double z)){double l=__builtin_sqrt(x*x+y*y+z*z);if(l<1e-12)return;x/=l;y/=l;z/=l;double c=cos(d*RAD),s=sin(d*RAD),k=1-c;f32 R[9]={x*x*k+c,x*y*k-z*s,x*z*k+y*s,y*x*k+z*s,y*y*k+c,y*z*k-x*s,z*x*k-y*s,z*y*k+x*s,z*z*k+c};for(int r=0;r<3;r++){f32*a=M+r*4,b[3]={a[0],a[1],a[2]};for(int i=0;i<3;i++)a[i]=b[0]*R[i]+b[1]*R[3+i]+b[2]*R[6+i];}}
API(void,camera,(double x,double y,double z,double a,double b,double c)){eye[0]=x;eye[1]=y;eye[2]=z;tgt[0]=a;tgt[1]=b;tgt[2]=c;}API(void,fov,(double d)){fv=d<1?1:d>170?170:d;}
API(void,sky,(int a,int b)){lin(a,skt);lin(b,skb);}API(void,ambient,(int c)){lin(c,amb);}API(void,sun,(double x,double y,double z,int c)){double l=__builtin_sqrt(x*x+y*y+z*z);if(l<1e-9)return;sund[0]=x/l;sund[1]=y/l;sund[2]=z/l;lin(c,sunc);}
API(void,lamp,(double x,double y,double z,int c,double r)){if(nl>7)return;f32*l=lamps[nl++];l[0]=x;l[1]=y;l[2]=z;l[3]=r>0?1/(r*r):1;lin(c,l+4);}
API(void,fog,(int c,double a,double b)){lin(c,fogc);fog0=a;fog1=b;}API(void,shadow,(int on)){shad=on;}
API(void,color,(int c)){ccol=(c&255)<<16|(c&0xff00)|(c>>16&255);}API(void,alpha,(int a)){cal=a<0?0:a>255?255:a;}API(void,shine,(double v)){shi=clamp1(v);}API(void,glow,(double v)){glo=clamp1(v);}API(void,tile,(double n)){til=n<0?0:n>1000?1000:n;}
API(void,box,(double x,double y,double z,double w,double h,double d)){at(M_BOX,x,y,z,w,h,d);}
API(void,ball,(double x,double y,double z,double r)){f32 X=M[0]*x+M[1]*y+M[2]*z+M[3]-eye[0],Y=M[4]*x+M[5]*y+M[6]*z+M[7]-eye[1],Z=M[8]*x+M[9]*y+M[10]*z+M[11]-eye[2],R=r*(__builtin_fabsf(M[0])+__builtin_fabsf(M[1])+__builtin_fabsf(M[2]));at(R*R<(X*X+Y*Y+Z*Z)*.0009f?M_BALL2:M_BALL,x,y,z,r,r,r);}
API(void,tube,(double x,double y,double z,double r,double h)){at(M_TUBE,x,y,z,r,h,r);}API(void,cone,(double x,double y,double z,double r,double h)){at(M_CONE,x,y,z,r,h,r);}API(void,floor,(double x,double y,double z,double w,double d)){at(M_FLOOR,x,y,z,w,1,d);}
API(void,ring,(double x,double y,double z,double r,double t)){static int rm[41];if(!(r>0))return;int k=(int)(t/r*40+.5);if(k<1)k=1;if(k>40)k=40;if(!rm[k]){int id=rm[k]=newmesh();Mesh*m=ms+id;f32 q=k/40.f;for(int j=0;j<=16;j++)for(int i=0;i<=48;i++){f32 a=i*7.5f*RAD,b=j*22.5f*RAD,c=cos(b),s=sin(b),x=cos(a),z=sin(a);vadd(m,x*(1+q*c),q*s,z*(1+q*c),x*c,s,z*c,i/48.f*4,j/16.f);}grid(m,48,16,0);}at(rm[k],x,y,z,r,r,r);}
API(void,line,(double a,double b,double c,double d,double e,double f,double t)){f32 x=d-a,y=e-b,z=f-c,l=SQ(x*x+y*y+z*z);if(l<1e-9f)return;x/=l;y/=l;z/=l;f32 p[3]={0,0,0};if(__builtin_fabsf(y)<.9f)p[1]=1;else p[0]=1;f32 u[3]={p[1]*z-p[2]*y,p[2]*x-p[0]*z,p[0]*y-p[1]*x},q=SQ(u[0]*u[0]+u[1]*u[1]+u[2]*u[2])/(t/2);for(int i=0;i<3;i++)u[i]/=q;f32 v[3]={u[1]*z-u[2]*y,u[2]*x-u[0]*z,u[0]*y-u[1]*x};f32 o[12]={u[0],x*l,-v[0],(a+d)/2,u[1],y*l,-v[1],(b+e)/2,u[2],z*l,-v[2],(c+f)/2};add(t>.15?M_TUBE:M_BOX,o);}
API(int,mesh,(int id)){if(id<=0||id>=nm)id=newmesh();Mesh*m=ms+id;m->nv=m->nx=0;m->dirty=1;return edit=id;}
API(int,vert,(double x,double y,double z,double u,double v)){if(!edit)q_mesh(0);return vadd(ms+edit,x,y,z,0,0,0,u,v);}
API(void,face,(int a,int b,int c)){if(!edit)return;Mesh*m=ms+edit;if(a<0||b<0||c<0||a>=m->nv||b>=m->nv||c>=m->nv)return;tadd(m,a,b,c);}
API(void,draw,(int id)){if(id<=0||id>=nm||!ms[id].nx)return;add(id,ID);}
// ----- .obj -----
static const char*num(const char*p,f32*o){while(*p==' '||*p=='\t')p++;int s=0;if(*p=='-')s=1,p++;else if(*p=='+')p++;double v=0;while(*p>='0'&&*p<='9')v=v*10+*p++-'0';if(*p=='.'){double k=.1;p++;while(*p>='0'&&*p<='9')v+=(*p++-'0')*k,k*=.1;}if(*p=='e'||*p=='E'){p++;int n=0,t=0;if(*p=='-')n=1,p++;else if(*p=='+')p++;while(*p>='0'&&*p<='9')t=t*10+*p++-'0';while(t-->0)v=n?v/10:v*10;}*o=s?-v:v;return p;}
API(int,load,(const char*f)){int fd=I_Open(f,1);if(fd<0)return fd;Stat s;I_GetStt(fd,SS_FD,&s);u32 n=s.size;char*b=get(n+2);I_Read(fd,b,n);I_Close(fd);b[n]='\n';b[n+1]=0;int id=newmesh();Mesh*m=ms+id;f32*A[3]={0,0,0};int c[3]={0,0,0},k[3]={0,0,0};
  for(const char*p=b;*p;){while(*p==' ')p++;int w=-1;if(p[0]=='v')w=p[1]==' '||p[1]=='\t'?0:p[1]=='t'?1:p[1]=='n'?2:-1;if(w>=0){p+=w?2:1;GROW(A[w],k[w]+3,c[w],f32)for(int i=0;i<3;i++){f32 v=0;if(w!=1||i<2)p=num(p,&v);A[w][k[w]++]=v;}}
    else if(p[0]=='f'&&p[1]==' '){p++;int q[3]={0,0,0},j=0;for(;;){while(*p==' '||*p=='\t')p++;if(*p<'-'||*p>'9')break;int ix[3]={0,0,0};for(int i=0;i<3;i++){f32 v=0;const char*z=p;p=num(p,&v);ix[i]=p==z?0:(int)v;if(*p!='/')break;p++;}f32*P[3]={0,0,0};for(int i=0;i<3;i++){int t=ix[i];if(t<0)t+=k[i]/3+1;if(t>0&&t*3<=k[i])P[i]=A[i]+(t-1)*3;}if(!P[0])continue;int v=vadd(m,P[0][0],P[0][1],P[0][2],P[2]?P[2][0]:0,P[2]?P[2][1]:0,P[2]?P[2][2]:0,P[1]?P[1][0]:0,P[1]?1-P[1][1]:0);if(j<2)q[j]=v;else{tadd(m,q[0],q[1],v);q[1]=v;}j++;}}
    while(*p&&*p!='\n')p++;if(*p)p++;}
  if(!m->nx){nm--;return-249;}return id;}
// ----- 絵の貼り付け -----
static u32 tx[1025];
API(void,texture,(int i)){int re=i<0;if(re)i=-i;if(i<1||i>1023||!G->imgw(i)){ctex=0;return;}if(!tx[i]||re){int w=G->imgw(i),h=G->imgh(i);G->target(i);u32*p=G->pixels();G->target(0);if(!tx[i])gl(GenTextures)(1,tx+i);gl(BindTexture)(GL_TEXTURE_2D,tx[i]);gl(TexImage2D)(GL_TEXTURE_2D,0,GL_SRGB8_ALPHA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,p);gl(GenerateMipmap)(GL_TEXTURE_2D);gl(TexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);gl(TexParameteri)(GL_TEXTURE_2D,0x84fe,8);gl(BindTexture)(GL_TEXTURE_2D,0);}ctex=i;}
// ----- シェーダー -----
static const char VS[]="#version 300 es\n"
"layout(location=0)in vec3 p;layout(location=1)in vec3 n;layout(location=2)in vec2 u;layout(location=3)in vec4 a;layout(location=4)in vec4 b;layout(location=5)in vec4 c;layout(location=6)in vec4 k;layout(location=7)in uint t;\n"
"uniform mat4 V,S;uniform vec3 E;out vec3 w,N;out vec4 col;out vec2 uv;out vec4 s;flat out vec2 mt;\n"
"void main(){vec4 q=vec4(p,1);w=vec3(dot(a,q),dot(b,q),dot(c,q));vec3 x=vec3(a.x,b.x,c.x),y=vec3(a.y,b.y,c.y),z=vec3(a.z,b.z,c.z);vec3 X=cross(y,z);N=normalize((X*n.x+cross(z,x)*n.y+cross(x,y)*n.z)*(dot(X,x)<0.?-1.:1.));"
"col=k;col.rgb=k.rgb*k.rgb*(k.rgb*.3053+.6822)+k.rgb*.0125;uv=u*float(t>>16)/64.;mt=vec2(float(t&255u),float(t>>8&255u))/255.;s=S*vec4(w+N*.02*length(w-E)*.15,1);gl_Position=V*vec4(w,1);}";
static const char FS[]="#version 300 es\n"
"precision highp float;precision highp sampler2DShadow;in vec3 w,N;in vec4 col,s;in vec2 uv;flat in vec2 mt;out vec4 o;uniform vec3 E,D,L,A,Z,H;uniform vec4 G;uniform float T,Q,F0;uniform sampler2D tx;uniform sampler2DShadow sh;uniform vec4 P[8];uniform vec3 C[8];uniform int n;\n"
"vec3 sky(vec3 d){return mix(H,Z,pow(clamp(d.y,0.,1.),.6));}\n"
"void main(){vec4 k=col;if(T>0.){vec4 t=texture(tx,uv);k*=t;}vec3 v=E-w;float d=length(v);v/=d;vec3 m=normalize(N);if(dot(m,v)<0.)m=-m;float ln=dot(m,D),f=1.;\n"
"if(Q>0.&&ln>0.){vec3 c=s.xyz*.5+.5;if(all(lessThan(abs(s.xyz),vec3(.995)))){c.z-=.0008;f=0.;for(int y=-1;y<2;y++)for(int x=-1;x<2;x++)f+=texture(sh,c+vec3(vec2(x,y)*Q,0));f/=9.;vec2 e=smoothstep(vec2(.85),vec2(.99),abs(s.xy));f=mix(f,1.,max(e.x,e.y));}}\n"
"float g=mt.x,e=exp2(3.+g*8.);vec3 c=k.rgb*(A*(.65+.35*m.y)+L*max(ln,0.)*f),hh=normalize(D+v);float F=.04+.96*pow(1.-max(dot(m,v),0.),5.);c+=L*f*g*pow(max(dot(m,hh),0.),e)*(e+8.)*.03*step(0.,ln);\n"
"for(int i=0;i<n;i++){vec3 q=P[i].xyz-w;float r=dot(q,q),a=max(1.-r*P[i].w,0.);q/=sqrt(r);a*=a;c+=C[i]*a*(k.rgb*max(dot(m,q),0.)*1.6+g*pow(max(dot(m,normalize(q+v)),0.),e)*(e+8.)*.03);}\n"
"vec3 R=reflect(-v,m);c=mix(c,mix(A*.6,sky(R),smoothstep(-.1,.15,R.y)),g*F*.8+g*g*.12);c=mix(c,k.rgb*1.15,mt.y);if(G.w>0.)c=mix(c,G.rgb,clamp((d-F0)*G.w,0.,1.));\n"
"c=mix(c*12.92,1.055*pow(c,vec3(.41667))-.055,step(.0031,c));o=vec4(c,1)*k.a;}";
static const char DV[]="#version 300 es\nlayout(location=0)in vec3 p;layout(location=3)in vec4 a;layout(location=4)in vec4 b;layout(location=5)in vec4 c;uniform mat4 S;void main(){vec4 q=vec4(p,1);gl_Position=S*vec4(dot(a,q),dot(b,q),dot(c,q),1);}";
static const char DF[]="#version 300 es\nprecision lowp float;void main(){}";
static const char SV[]="#version 300 es\nuniform mat3 R;out vec3 d;void main(){vec2 p=vec2(gl_VertexID&1,gl_VertexID>>1)*4.-1.;d=R*vec3(p,1);gl_Position=vec4(p,1,1);}";
static const char SF[]="#version 300 es\nprecision highp float;in vec3 d;out vec4 o;uniform vec3 Z,H,D,L;void main(){vec3 q=normalize(d),c=mix(H,Z,pow(clamp(q.y,0.,1.),.6));float a=max(dot(q,D),0.);c+=L*(pow(a,900.)*2.+pow(a,24.)*.12);o=vec4(mix(c*12.92,1.055*pow(c,vec3(.41667))-.055,step(.0031,c)),1);}";
static u32 prog(const char*v,const char*f){u32 g=gl(CreateProgram)();for(int i=0;i<2;i++){u32 s=gl(CreateShader)(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);const char*q=i?f:v;
  const char*r=q;gl(ShaderSource)(s,1,&r,0);gl(CompileShader)(s);gl(AttachShader)(g,s);}gl(LinkProgram)(g);int ok;gl(GetProgramiv)(g,GL_LINK_STATUS,&ok);if(!ok){char l[1000];int n;gl(GetProgramInfoLog)(g,1000,&n,l);I_Write(2,l,n);for(int i=0;i<2;i++){u32 s[2];int c;gl(GetAttachedShaders)(g,2,&c,s);if(i<c){gl(GetShaderInfoLog)(s[i],1000,&n,l);I_Write(2,l,n);}}fail(0,"g3: shader");}return g;}
static u32 pm,pd,ps,sfb,stx,evao;static int SZ=2048,ww,wh;static int uV,uS,uE,uD,uL,uA,uZ,uH,uG,uF,uT,uQ,uP,uC,un,dS,sR,sZ,sH,sD,sL;
API(int,open,(const char*t,int w,int h)){if(GL)return 0;int m=F_Link("gfx");if(m<0)fail(-m,"gfx");G=((const GfxApi*(*)(void))F_Entry(m,"api"))();G->open(t,w,h);ww=G->width();wh=G->height();int r=(G->gl)(4);if(r<0)fail(0,"g3: 3D を描けません。このブラウザーでは WebGL2 が使えません。\n  ブラウザーの設定で、GPU (ハードウェア アクセラレーション) を入れてください");m=F_Link("gl");GL=((const GlApi*(*)(void))F_Entry(m,"api"))();
  pm=prog(VS,FS);pd=prog(DV,DF);ps=prog(SV,SF);
#define U(p,v,n) v=gl(GetUniformLocation)(p,n);
  U(pm,uV,"V")U(pm,uS,"S")U(pm,uE,"E")U(pm,uD,"D")U(pm,uL,"L")U(pm,uA,"A")U(pm,uZ,"Z")U(pm,uH,"H")U(pm,uG,"G")U(pm,uF,"F0")U(pm,uT,"T")U(pm,uQ,"Q")U(pm,uP,"P")U(pm,uC,"C")U(pm,un,"n")U(pd,dS,"S")U(ps,sR,"R")U(ps,sZ,"Z")U(ps,sH,"H")U(ps,sD,"D")U(ps,sL,"L")
  gl(UseProgram)(pm);int l;U(pm,l,"tx")gl(Uniform1i)(l,0);U(pm,l,"sh")gl(Uniform1i)(l,1);
  gl(GenTextures)(1,&stx);gl(ActiveTexture)(GL_TEXTURE1);gl(BindTexture)(GL_TEXTURE_2D,stx);gl(TexStorage2D)(GL_TEXTURE_2D,1,GL_DEPTH_COMPONENT24,SZ,SZ);gl(TexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);gl(TexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);gl(TexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);gl(TexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);gl(TexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);gl(TexParameteri)(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
  gl(GenFramebuffers)(1,&sfb);gl(BindFramebuffer)(GL_FRAMEBUFFER,sfb);gl(FramebufferTexture2D)(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,stx,0);gl(BindFramebuffer)(GL_FRAMEBUFFER,0);gl(ActiveTexture)(GL_TEXTURE0);
  gl(GenBuffers)(1,&ibuf);gl(GenVertexArrays)(1,&evao);__builtin_memcpy(M,ID,48);if(skt[2]==0&&skb[2]==0)q_sky(0x4d86c6,0xdce9f3);if(nm==1)prims();return 0;}
// ----- 出す -----
static f32 VP[16];
static void mul4(f32*o,const f32*a,const f32*b){for(int c=0;c<4;c++)for(int r=0;r<4;r++){f32 s=0;for(int k=0;k<4;k++)s+=a[k*4+r]*b[c*4+k];o[c*4+r]=s;}}
static void look(f32*o,const f32*e,const f32*t,f32*R){f32 f[3]={t[0]-e[0],t[1]-e[1],t[2]-e[2]},l=SQ(f[0]*f[0]+f[1]*f[1]+f[2]*f[2]);if(l<1e-9f)f[2]=-1,l=1;for(int i=0;i<3;i++)f[i]/=l;f32 up[3]={0,1,0};if(__builtin_fabsf(f[1])>.9999f)up[1]=0,up[2]=f[1]>0?1:-1;f32 s[3]={f[1]*up[2]-f[2]*up[1],f[2]*up[0]-f[0]*up[2],f[0]*up[1]-f[1]*up[0]};l=SQ(s[0]*s[0]+s[1]*s[1]+s[2]*s[2]);for(int i=0;i<3;i++)s[i]/=l;f32 u[3]={s[1]*f[2]-s[2]*f[1],s[2]*f[0]-s[0]*f[2],s[0]*f[1]-s[1]*f[0]};
  for(int i=0;i<3;i++){o[i*4]=s[i];o[i*4+1]=u[i];o[i*4+2]=-f[i];o[i*4+3]=0;}o[12]=-(s[0]*e[0]+s[1]*e[1]+s[2]*e[2]);o[13]=-(u[0]*e[0]+u[1]*e[1]+u[2]*e[2]);o[14]=f[0]*e[0]+f[1]*e[1]+f[2]*e[2];o[15]=1;if(R)for(int i=0;i<3;i++){R[i]=s[i];R[3+i]=u[i];R[6+i]=f[i];}}
static void matrices(f32*R){f32 V[16];look(V,eye,tgt,R);f32 f=cos(fv*RAD/2)/sin(fv*RAD/2),a=(f32)ww/wh,d=SQ((eye[0]-tgt[0])*(eye[0]-tgt[0])+(eye[1]-tgt[1])*(eye[1]-tgt[1])+(eye[2]-tgt[2])*(eye[2]-tgt[2])),n=d*.01f,r=d*400+4000;if(n<.02f)n=.02f;if(n>.5f)n=.5f;f32 P[16]={f/a,0,0,0,0,f,0,0,0,0,(r+n)/(n-r),-1,0,0,2*r*n/(n-r),0};mul4(VP,P,V);if(R)for(int i=0;i<3;i++)R[i]*=a/f,R[3+i]/=f;}
static void inst(int o){for(int i=0;i<3;i++)gl(VertexAttribPointer)(3+i,4,GL_FLOAT,0,56,(void*)(long)(o+i*16));gl(VertexAttribPointer)(6,4,GL_UNSIGNED_BYTE,1,56,(void*)(long)(o+48));gl(VertexAttribIPointer)(7,1,GL_UNSIGNED_INT,56,(void*)(long)(o+52));}
static void bat(Batch*b){gl(BindVertexArray)(ms[b->mesh].vao);inst(b->at);gl(DrawElementsInstanced)(GL_TRIANGLES,ms[b->mesh].cnt,GL_UNSIGNED_INT,0,b->n);}
static void settex(int t){static int last;if(t==last)return;if(!t!=!last)gl(Uniform1f)(uT,t?1:0);if(t)gl(BindTexture)(GL_TEXTURE_2D,tx[t]);last=t;}
static void sortt(int l,int r){while(l<r){f32 p=tr[(l+r)>>1].d;int i=l,j=r;while(i<=j){while(tr[i].d>p)i++;while(tr[j].d<p)j--;if(i<=j){struct Tr t=tr[i];tr[i++]=tr[j];tr[j--]=t;}}if(j-l<r-i){sortt(l,j);l=i;}else{sortt(i,r);r=j;}}}
API(void,show,(void)){if(!GL)q_open("g3",800,500);int tot=0;for(int i=1;i<nm;i++)for(Batch*b=ms[i].b;b;b=b->next){b->at=tot;tot+=b->n*56;}int tat=tot;tot+=ntr*56;f32 R[9],S[16];matrices(R);
  gl(BindBuffer)(GL_ARRAY_BUFFER,ibuf);if(tot){gl(BufferData)(GL_ARRAY_BUFFER,tot,0,GL_STREAM_DRAW);for(int i=1;i<nm;i++)for(Batch*b=ms[i].b;b;b=b->next)if(b->n)gl(BufferSubData)(GL_ARRAY_BUFFER,b->at,b->n*56,b->v);if(ntr){sortt(0,ntr-1);static In*tv;static int ct;GROW(tv,ntr,ct,In)for(int i=0;i<ntr;i++)tv[i]=tr[i].i;gl(BufferSubData)(GL_ARRAY_BUFFER,tat,ntr*56,tv);}}
  int sh=shad&&any;if(sh){// 影: 太陽から見た奥行きを 1 枚描く。範囲は、描いた形ぜんぶか、広すぎれば見ている所のまわり
    f32 c[3],r=0;for(int i=0;i<3;i++){c[i]=(bmin[i]+bmax[i])/2;f32 d=(bmax[i]-bmin[i])/2;r+=d*d;}r=SQ(r);f32 dx=eye[0]-tgt[0],dy=eye[1]-tgt[1],dz=eye[2]-tgt[2],m=SQ(dx*dx+dy*dy+dz*dz)*1.6f+2;if(r>m){r=m;for(int i=0;i<3;i++)c[i]=tgt[i];}r*=1.02f;f32 V[16],e[3],z[3]={0,0,0};look(V,sund,z,0);for(int i=0;i<3;i++)e[i]=V[i]*c[0]+V[4+i]*c[1]+V[8+i]*c[2];f32 q=2*r/SZ;e[0]=__builtin_floorf(e[0]/q)*q;e[1]=__builtin_floorf(e[1]/q)*q;f32 far=r*4;
    __builtin_memcpy(S,V,64);for(int i=0;i<4;i++){S[i*4]/=r;S[i*4+1]/=r;S[i*4+2]/=-far;}S[12]=-e[0]/r;S[13]=-e[1]/r;S[14]=e[2]/far;
    gl(BindFramebuffer)(GL_FRAMEBUFFER,sfb);gl(Viewport)(0,0,SZ,SZ);gl(Enable)(GL_DEPTH_TEST);gl(DepthMask)(1);gl(Clear)(GL_DEPTH_BUFFER_BIT);gl(Enable)(GL_POLYGON_OFFSET_FILL);gl(PolygonOffset)(2,4);gl(UseProgram)(pd);gl(UniformMatrix4fv)(dS,1,0,S);for(int i=1;i<nm;i++)if(i!=M_FLOOR)for(Batch*b=ms[i].b;b;b=b->next)if(b->n)bat(b);gl(Disable)(GL_POLYGON_OFFSET_FILL);gl(BindFramebuffer)(GL_FRAMEBUFFER,0);}
  gl(Viewport)(0,0,ww,wh);gl(Disable)(GL_BLEND);gl(Clear)(GL_DEPTH_BUFFER_BIT);gl(Disable)(GL_DEPTH_TEST);gl(UseProgram)(ps);gl(BindVertexArray)(evao);gl(UniformMatrix3fv)(sR,1,0,R);gl(Uniform3fv)(sZ,1,skt);gl(Uniform3fv)(sH,1,skb);gl(Uniform3fv)(sD,1,sund);gl(Uniform3fv)(sL,1,sunc);gl(DrawArrays)(GL_TRIANGLES,0,3);
  gl(UseProgram)(pm);gl(Enable)(GL_DEPTH_TEST);gl(DepthFunc)(GL_LEQUAL);gl(UniformMatrix4fv)(uV,1,0,VP);if(sh)gl(UniformMatrix4fv)(uS,1,0,S);gl(Uniform1f)(uQ,sh?1.f/SZ:0);gl(Uniform3fv)(uE,1,eye);gl(Uniform3fv)(uD,1,sund);gl(Uniform3f)(uL,sunc[0]*1.05f,sunc[1]*1.05f,sunc[2]*1.05f);gl(Uniform3fv)(uA,1,amb);gl(Uniform3fv)(uZ,1,skt);gl(Uniform3fv)(uH,1,skb);gl(Uniform4f)(uG,fogc[0],fogc[1],fogc[2],fog1>fog0?1/(fog1-fog0):0);gl(Uniform1f)(uF,fog0);gl(Uniform1i)(un,nl);if(nl){f32 a[32],c[24];for(int i=0;i<nl;i++){for(int k=0;k<4;k++)a[i*4+k]=lamps[i][k];for(int k=0;k<3;k++)c[i*3+k]=lamps[i][4+k];}gl(Uniform4fv)(uP,nl,a);gl(Uniform3fv)(uC,nl,c);}
  gl(BindBuffer)(GL_ARRAY_BUFFER,ibuf);for(int i=1;i<nm;i++)for(Batch*b=ms[i].b;b;b=b->next)if(b->n){settex(b->tex);bat(b);b->n=0;}
  if(ntr){gl(Enable)(GL_BLEND);gl(BlendFunc)(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);gl(DepthMask)(0);for(int i=0;i<ntr;){int j=i+1;while(j<ntr&&tr[j].mesh==tr[i].mesh&&tr[j].tex==tr[i].tex)j++;settex(tr[i].tex);gl(BindVertexArray)(ms[tr[i].mesh].vao);inst(tat+i*56);gl(DrawElementsInstanced)(GL_TRIANGLES,ms[tr[i].mesh].cnt,GL_UNSIGNED_INT,0,j-i);i=j;}gl(DepthMask)(1);gl(Disable)(GL_BLEND);}
  gl(BindVertexArray)(0);ntr=nl=any=0;sp=0;M=st[0];__builtin_memcpy(M,ID,48);G->show();}
static int proj(double x,double y,double z,f32*o){if(!ww)return 0;matrices(0);f32 w=VP[3]*x+VP[7]*y+VP[11]*z+VP[15];if(w<=0)return 0;o[0]=((VP[0]*x+VP[4]*y+VP[8]*z+VP[12])/w+1)*ww/2;o[1]=(1-(VP[1]*x+VP[5]*y+VP[9]*z+VP[13])/w)*wh/2;return 1;}
API(double,screenx,(double x,double y,double z)){f32 o[2];return proj(x,y,z,o)?o[0]:-10000;}API(double,screeny,(double x,double y,double z)){f32 o[2];return proj(x,y,z,o)?o[1]:-10000;}
// ----- 入口 -----
static G3Api A_;EXPORT("api") const G3Api*api(void){
#define SET(r,n,a,c) A_.n=q_##n;
  G3_LIST(SET) if(nm==1)M=st[0];return&A_;}
// BASIC09 の RUN g3("box",x,y,z,w,h,d)
typedef struct{char*p;int n;}Arg;static double dn(Arg*a){return a->n==8?*(double*)a->p:a->n==4?*(int*)a->p:*(u8*)a->p;}static int in(Arg*a){return a->n==4?*(int*)a->p:(int)__builtin_floor(dn(a)+.5);}static void ret(Arg*a,double v){if(a->n==8)*(double*)a->p=v;else if(a->n==4)*(int*)a->p=(int)v;else*(u8*)a->p=(u8)v;}
static const char*zs(Arg*a){static char o[4100];int i=0;while(i<a->n&&i<4096&&(u8)a->p[i]!=255)o[i]=a->p[i],i++;o[i]=0;return o;}static int eq(Arg*a,const char*s){int i=0;for(;i<a->n&&(u8)a->p[i]!=255;i++){int c=a->p[i];if(c>='A'&&c<='Z')c+=32;if(c!=s[i]||!s[i])return 0;}return!s[i];}
#define D(i) dn(a+i)
#define I(i) in(a+i)
#define F(s,k,x) if(eq(a,s)){if(n!=k+1)return 56;x;return 0;}
EXPORT("g3_v") int g3_v(int n,Arg*a){if(n<1)return 56;
F("box",6,q_box(D(1),D(2),D(3),D(4),D(5),D(6)))F("ball",4,q_ball(D(1),D(2),D(3),D(4)))F("color",1,q_color(I(1)))F("move",3,q_move(D(1),D(2),D(3)))F("turn",4,q_turn(D(1),D(2),D(3),D(4)))F("scale",3,q_scale(D(1),D(2),D(3)))F("push",0,q_push())F("pop",0,q_pop())F("home",0,q_home())F("show",0,q_show())F("open",3,q_open(zs(a+1),I(2),I(3)))F("camera",6,q_camera(D(1),D(2),D(3),D(4),D(5),D(6)))
F("tube",5,q_tube(D(1),D(2),D(3),D(4),D(5)))F("cone",5,q_cone(D(1),D(2),D(3),D(4),D(5)))F("ring",5,q_ring(D(1),D(2),D(3),D(4),D(5)))F("floor",5,q_floor(D(1),D(2),D(3),D(4),D(5)))F("line",7,q_line(D(1),D(2),D(3),D(4),D(5),D(6),D(7)))F("alpha",1,q_alpha(I(1)))F("shine",1,q_shine(D(1)))F("glow",1,q_glow(D(1)))F("texture",1,q_texture(I(1)))F("tile",1,q_tile(D(1)))
F("fov",1,q_fov(D(1)))F("sky",2,q_sky(I(1),I(2)))F("sun",4,q_sun(D(1),D(2),D(3),I(4)))F("ambient",1,q_ambient(I(1)))F("lamp",5,q_lamp(D(1),D(2),D(3),I(4),D(5)))F("fog",3,q_fog(I(1),D(2),D(3)))F("shadow",1,q_shadow(I(1)))F("load",2,ret(a+2,q_load(zs(a+1))))F("mesh",2,ret(a+2,q_mesh(I(1))))F("vert",5,q_vert(D(1),D(2),D(3),D(4),D(5)))F("vert",6,ret(a+6,q_vert(D(1),D(2),D(3),D(4),D(5))))F("face",3,q_face(I(1),I(2),I(3)))F("draw",1,q_draw(I(1)))
F("screen",5,(ret(a+4,q_screenx(D(1),D(2),D(3))),ret(a+5,q_screeny(D(1),D(2),D(3)))))return 43;}
