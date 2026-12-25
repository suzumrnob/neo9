// gl: OpenGL ES 3.0 の副プログラム。使い方は普通の OpenGL ES と同じ (#include <GLES3/gl3.h>、cc x.c -lGL)
// 命令は、このプロセスのメモリーの中の輪に並べて書くだけ。GPU 係 (gpu.js、別のスレッド) がそれを読んで WebGL2 で描く。
// プログラムの計算と描画が同時に進み、命令 1 つごとの連絡はしない。答えが要るもの (glGet... など) のときだけ待つ
#include <os9.h>
#include <GLES3/gl3.h>
#include "gl_auto.h"
// モジュールには標準ライブラリーが付かないので、要るものはここに
static u32 zlen(const char*s){const char*e=s;while(*e)e++;return e-s;}static void zcpy(char*d,const char*s,int n){while(n-->0&&(*d++=*s++));}
#define API(r,n,a) EXPORT(#n) r n a
SYS("F$GL") int F_GL(void*win,void*ctl);
#define RW (2u<<20)                                    // 輪の大きさ (4 バイト単位): 8MB
#define INL (1u<<20)                                   // これより大きいデータは、写さずに直接読んでもらって待つ
// ----- GPU 係と分け合う場所 (gpu.js と同じ並び) -----
static struct{u32 magic,*ring,words,head,tail;int sleep;int swaps,shown;int done,w,h,samples,lost,frames,rsv[2];union{u32 u[4096];int i[4096];float f[4096];long long l[2048];char c[16384];}r;} H;
#define AT __attribute__((target("atomics")))
AT static void waiton(void*p,int v){__builtin_wasm_memory_atomic_wait32((int*)p,v,50000000);}AT static void wake(void*p){__builtin_wasm_memory_atomic_notify((int*)p,1);}
static void*gwin;static int on;static u32*w,*lim,at;                    // w: 次に書く所  lim: ここまでは確かめずに書ける  at: w までに書いた量 (輪を何周しても増え続ける番号)
static u32*base;
static void die_(const char*m){I_Write(2,m,zlen(m));F_Exit(0x101);}
static void pub(void){at+=w-base;base=w;__atomic_store_n(&H.head,at,__ATOMIC_SEQ_CST);if(__atomic_load_n(&H.sleep,__ATOMIC_SEQ_CST))wake(&H.head);}
static void chk(void){F_ID();if(H.lost)die_("gl: the GPU context was lost\n");}
static u32*room(u32 n){                                // n: 要る量 (見出しも入れて)
  if(!on)die_("gl: no OpenGL context (SDL_GL_CreateContext or gl_open first)\n");
  if(n>RW/2)die_("gl: command too long\n");
  u32*e=H.ring+RW;u32 sk=w+n>e?e-w:0;pub();for(;;){u32 t=__atomic_load_n(&H.tail,__ATOMIC_SEQ_CST),fr=RW-(at-t);if(fr>=n+sk){
    if(sk||w==e){if(sk)*w=OP_skip|(sk-1)<<10;at+=e-base;w=base=H.ring;fr-=sk;__atomic_store_n(&H.head,at,__ATOMIC_SEQ_CST);}
    u32 k=n>16384?n:16384;if(k>fr)k=fr;lim=w+k;if(lim>e)lim=e;return w;}waiton(&H.tail,t);chk();}}
static inline u32*cmd(u32 op,u32 n){u32*p=w;if(__builtin_expect(p+n+1>lim,0))p=room(n+1);*p=op|n<<10;w=p+n+1;return p+1;}
#define CMD(op,n) __attribute__((unused)) u32*p=cmd(op,n)
#define FA(i,v) (((float*)p)[i]=(v))
static int fin(void){CMD(OP_sync,1);static int q;p[0]=++q;pub();for(int d;(d=__atomic_load_n(&H.done,__ATOMIC_SEQ_CST))!=q;){waiton(&H.done,d);chk();}return H.r.i[0];}
// データつきの命令: 引数 n 個のあとに [番地, 長さ]。小さければ輪に写し、大きければ元の場所を直接読んでもらう
static int big;static u32*dcmd(u32 op,u32 n,const void*s,u32 len){if(s&&len<=INL){u32 k=(len+3)>>2,*p=cmd(op,n+2+k);p[n]=(u32)(p+n+2);p[n+1]=len;__builtin_memcpy(p+n+2,s,len);big=0;return p;}u32*p=cmd(op,n+2);p[n]=(u32)s;p[n+1]=s?len:0;big=s!=0;return p;}
#define DCMD(op,n,s,len) __attribute__((unused)) u32*p=dcmd(op,n,s,len)
#define DEND if(big)fin()
static u32 slen(const char*s){return zlen(s)+1;}
GL_AUTO
// ----- 名前の番号 ----- 種類ごとに手元で決める。GPU 係は、初めて使われたときに作る
enum{K_B,K_T,K_P,K_S,K_F,K_R,K_V,K_Y,K_Q,K_X,K_N};
static u32 nid[K_N];static u32*fre[K_N];static int nf[K_N],cf[K_N];
static u32*mget(u32 n){static u32*top,*end;n=(n+15)&~15;if((char*)top+n>(char*)end){u32 pg=(n+0x3ffff)>>16;long a=__builtin_wasm_memory_grow(0,pg);if(a<0)die_("gl: memory full\n");top=(u32*)(a<<16);end=(u32*)((a+pg)<<16);}u32*r=top;top+=n/4;return r;}
static u32 newid(int k){return nf[k]?fre[k][--nf[k]]:++nid[k];}
static void gen(int k,int n,u32*o){for(int i=0;i<n;i++)o[i]=newid(k);}
static void freeid(int k,u32 i){if(nf[k]==cf[k]){int c=cf[k]?cf[k]*2:64;u32*q=mget(c*4);if(nf[k])__builtin_memcpy(q,fre[k],nf[k]*4);fre[k]=q;cf[k]=c;}fre[k][nf[k]++]=i;}
static u32 vao,abuf,upbuf,pkbuf;static u32 el0;static u32*elv;static u32 nel;   // 今つながっているもの (データを写すかどうかの判断に要る)
static u32*elem(void){if(!vao)return&el0;if(vao>=nel){u32 c=vao*2+64,*q=mget(c*4);__builtin_memset(q,0,c*4);if(nel)__builtin_memcpy(q,elv,nel*4);elv=q;nel=c;}return elv+vao;}
static void del(int k,int n,const u32*a){for(int i=0;i<n;i++)if(a[i]){CMD(OP_delete,2);p[0]=k;p[1]=a[i];if(k==K_B){if(abuf==a[i])abuf=0;if(upbuf==a[i])upbuf=0;if(pkbuf==a[i])pkbuf=0;if(*elem()==a[i])*elem()=0;}if(k==K_V){if(a[i]<nel)elv[a[i]]=0;if(vao==a[i])vao=0;}if(k!=K_P&&k!=K_S)freeid(k,a[i]);}}
#define GD(N,k) API(void,glGen##N,(GLsizei n,GLuint*o)){gen(k,n,o);}API(void,glDelete##N,(GLsizei n,const GLuint*a)){del(k,n,a);}
GD(Buffers,K_B)GD(Textures,K_T)GD(Framebuffers,K_F)GD(Renderbuffers,K_R)GD(VertexArrays,K_V)GD(Samplers,K_Y)GD(Queries,K_Q)GD(TransformFeedbacks,K_X)
API(GLuint,glCreateProgram,(void)){u32 i=newid(K_P);CMD(OP_create,3);p[0]=K_P;p[1]=i;p[2]=0;return i;}
API(GLuint,glCreateShader,(GLenum t)){u32 i=newid(K_S);CMD(OP_create,3);p[0]=K_S;p[1]=i;p[2]=t;return i;}
API(void,glDeleteProgram,(GLuint a)){del(K_P,1,&a);}API(void,glDeleteShader,(GLuint a)){del(K_S,1,&a);}
static int is(int k,u32 i){if(!i)return 0;CMD(OP_isobj,2);p[0]=k;p[1]=i;return fin();}
#define IS(N,k) API(GLboolean,glIs##N,(GLuint i)){return is(k,i);}
IS(Buffer,K_B)IS(Texture,K_T)IS(Program,K_P)IS(Shader,K_S)IS(Framebuffer,K_F)IS(Renderbuffer,K_R)IS(VertexArray,K_V)IS(Sampler,K_Y)IS(Query,K_Q)IS(TransformFeedback,K_X)
// ----- 手元のメモリーの頂点 ----- VBO を使わない古い書き方。描くときに要るところだけ送る
static struct{const char*ptr;int size,type,norm,stride,integer;}at_[16];static u32 cl,en0;
static int tsz(u32 t){switch(t){case GL_BYTE:case GL_UNSIGNED_BYTE:return 1;case GL_SHORT:case GL_UNSIGNED_SHORT:case GL_HALF_FLOAT:return 2;}return 4;}
static void attr(u32 i,int n,u32 t,int nm,int st,const void*o,int in){if(i<16){if(!abuf&&o){at_[i].ptr=o;at_[i].size=n;at_[i].type=t;at_[i].norm=nm;at_[i].stride=st;at_[i].integer=in;cl|=1u<<i;return;}cl&=~(1u<<i);}
  if(in){CMD(OP_glVertexAttribIPointer,5);p[0]=i;p[1]=n;p[2]=t;p[3]=st;p[4]=(u32)o;}else{CMD(OP_glVertexAttribPointer,6);p[0]=i;p[1]=n;p[2]=t;p[3]=nm;p[4]=st;p[5]=(u32)o;}}
API(void,glVertexAttribPointer,(GLuint i,GLint n,GLenum t,GLboolean nm,GLsizei st,const void*o)){attr(i,n,t,nm,st,o,0);}API(void,glVertexAttribIPointer,(GLuint i,GLint n,GLenum t,GLsizei st,const void*o)){attr(i,n,t,0,st,o,1);}
API(void,glEnableVertexAttribArray,(GLuint i)){if(!vao&&i<16)en0|=1u<<i;CMD(OP_glEnableVertexAttribArray,1);p[0]=i;}API(void,glDisableVertexAttribArray,(GLuint i)){if(!vao&&i<16)en0&=~(1u<<i);CMD(OP_glDisableVertexAttribArray,1);p[0]=i;}
static void upload(int n){for(int i=0;i<16;i++)if(cl&en0&1u<<i){int z=at_[i].size*tsz(at_[i].type),st=at_[i].stride?at_[i].stride:z;if((at_[i].type&~1)==0x8d9e||at_[i].type==0x8368)z=4;DCMD(OP_clientattr,6,at_[i].ptr,n>0?(n-1)*st+z:0);p[0]=i;p[1]=at_[i].size;p[2]=at_[i].type;p[3]=at_[i].norm;p[4]=at_[i].stride;p[5]=at_[i].integer;DEND;}{CMD(OP_clientend,1);p[0]=abuf;}}
#define CLI (!vao&&(cl&en0))
API(void,glDrawArrays,(GLenum m,GLint f,GLsizei n)){if(CLI)upload(f+n);CMD(OP_glDrawArrays,3);p[0]=m;p[1]=f;p[2]=n;}
API(void,glDrawArraysInstanced,(GLenum m,GLint f,GLsizei n,GLsizei k)){if(CLI)upload(f+n);CMD(OP_glDrawArraysInstanced,4);p[0]=m;p[1]=f;p[2]=n;p[3]=k;}
static void elems(u32 m,int n,u32 t,const void*o,int k){if(n<=0)return;u32 e=*elem();if(CLI){u32 mx=0;if(e){CMD(OP_getbuf,3);p[0]=GL_ELEMENT_ARRAY_BUFFER;p[1]=(u32)o;p[2]=n|(tsz(t)<<28);mx=fin();}else for(int i=0;i<n;i++){u32 v=t==GL_UNSIGNED_BYTE?((u8*)o)[i]:t==GL_UNSIGNED_SHORT?((u16*)o)[i]:((u32*)o)[i];if(v>mx&&v!=(t==GL_UNSIGNED_BYTE?255u:t==GL_UNSIGNED_SHORT?65535u:~0u))mx=v;}upload(mx+1);}
  if(!e){DCMD(OP_drawclient,4,o,n*tsz(t));p[0]=m;p[1]=n;p[2]=t;p[3]=k;DEND;return;}if(k<0){CMD(OP_glDrawElements,4);p[0]=m;p[1]=n;p[2]=t;p[3]=(u32)o;}else{CMD(OP_glDrawElementsInstanced,5);p[0]=m;p[1]=n;p[2]=t;p[3]=(u32)o;p[4]=k;}}
API(void,glDrawElements,(GLenum m,GLsizei n,GLenum t,const void*o)){elems(m,n,t,o,-1);}API(void,glDrawElementsInstanced,(GLenum m,GLsizei n,GLenum t,const void*o,GLsizei k)){elems(m,n,t,o,k);}API(void,glDrawRangeElements,(GLenum m,GLuint a,GLuint b,GLsizei n,GLenum t,const void*o)){elems(m,n,t,o,-1);}
// ----- つなぐ -----
static void bound(u32 t,u32 b){switch(t){case GL_ARRAY_BUFFER:abuf=b;break;case GL_ELEMENT_ARRAY_BUFFER:*elem()=b;break;case GL_PIXEL_UNPACK_BUFFER:upbuf=b;break;case GL_PIXEL_PACK_BUFFER:pkbuf=b;}}
API(void,glBindBuffer,(GLenum t,GLuint b)){bound(t,b);CMD(OP_glBindBuffer,2);p[0]=t;p[1]=b;}
API(void,glBindBufferBase,(GLenum t,GLuint i,GLuint b)){CMD(OP_glBindBufferBase,3);p[0]=t;p[1]=i;p[2]=b;}API(void,glBindBufferRange,(GLenum t,GLuint i,GLuint b,GLintptr o,GLsizeiptr n)){CMD(OP_glBindBufferRange,5);p[0]=t;p[1]=i;p[2]=b;p[3]=o;p[4]=n;}
API(void,glBindVertexArray,(GLuint v)){if(v==vao)return;vao=v;CMD(OP_glBindVertexArray,1);p[0]=v;}
API(void,glBindFramebuffer,(GLenum t,GLuint f)){CMD(OP_bindfb,2);p[0]=t;p[1]=f;}API(void,glUseProgram,(GLuint g)){CMD(OP_useprog,1);p[0]=g;}
static void enab(u32 c,int o){CMD(OP_enable,2);p[0]=c;p[1]=o;}API(void,glEnable,(GLenum c)){enab(c,1);}API(void,glDisable,(GLenum c)){enab(c,0);}
API(void,glFlush,(void)){if(on)pub();}API(void,glFinish,(void)){CMD(OP_finish,0);fin();}
// ----- シェーダー -----
API(void,glShaderSource,(GLuint s,GLsizei n,const GLchar*const*v,const GLint*l)){u32 t=0;for(int i=0;i<n;i++)t+=l&&l[i]>=0?(u32)l[i]:zlen(v[i]);CMD(OP_source,3+(t+3)/4);p[0]=s;p[1]=(u32)(p+3);p[2]=t;char*o=(char*)(p+3);for(int i=0;i<n;i++){u32 k=l&&l[i]>=0?(u32)l[i]:zlen(v[i]);__builtin_memcpy(o,v[i],k);o+=k;}}
API(void,glCompileShader,(GLuint s)){CMD(OP_compile,1);p[0]=s;}API(void,glLinkProgram,(GLuint g)){CMD(OP_link,1);p[0]=g;}
API(void,glBindAttribLocation,(GLuint g,GLuint i,const GLchar*n)){DCMD(OP_bindattr,2,n,slen(n));p[0]=g;p[1]=i;}
API(void,glTransformFeedbackVaryings,(GLuint g,GLsizei n,const GLchar*const*v,GLenum m)){char b[4000];int k=0;for(int i=0;i<n&&k<3800;i++){int z=slen(v[i]);if(z>200)z=200;__builtin_memcpy(b+k,v[i],z);k+=z;b[k-1]=1;}DCMD(OP_tfvary,2,b,k);p[0]=g;p[1]=m;}
static int loc(int k,u32 g,const char*n){DCMD(OP_getloc,2,n,slen(n));p[0]=k;p[1]=g;return fin();}
API(GLint,glGetUniformLocation,(GLuint g,const GLchar*n)){return loc(0,g,n);}API(GLint,glGetAttribLocation,(GLuint g,const GLchar*n)){return loc(1,g,n);}API(GLint,glGetFragDataLocation,(GLuint g,const GLchar*n)){return loc(2,g,n);}API(GLuint,glGetUniformBlockIndex,(GLuint g,const GLchar*n)){return loc(3,g,n);}
API(void,glGetUniformIndices,(GLuint g,GLsizei n,const GLchar*const*v,GLuint*o)){for(int i=0;i<n;i++)o[i]=loc(4,g,v[i]);}
static void uni(int l,int kind,int n,int k,const void*v){if(l<0||n<=0)return;DCMD(OP_uniform,2,v,n*k*4);p[0]=l;p[1]=kind;DEND;}
#define UV(N,T,k,kind) API(void,glUniform##N##v,(GLint l,GLsizei n,const T*v)){uni(l,kind,n,k,v);}
UV(1f,GLfloat,1,1)UV(2f,GLfloat,2,2)UV(3f,GLfloat,3,3)UV(4f,GLfloat,4,4)UV(1i,GLint,1,5)UV(2i,GLint,2,6)UV(3i,GLint,3,7)UV(4i,GLint,4,8)UV(1ui,GLuint,1,9)UV(2ui,GLuint,2,10)UV(3ui,GLuint,3,11)UV(4ui,GLuint,4,12)
#define UM(N,k,kind) API(void,glUniformMatrix##N##fv,(GLint l,GLsizei n,GLboolean t,const GLfloat*v)){if(l<0||n<=0)return;DCMD(OP_matrix,3,v,n*k*4);p[0]=l;p[1]=kind;p[2]=t;DEND;}
UM(2,4,0)UM(3,9,1)UM(4,16,2)UM(2x3,6,3)UM(3x2,6,4)UM(2x4,8,5)UM(4x2,8,6)UM(3x4,12,7)UM(4x3,12,8)
API(void,glVertexAttrib1fv,(GLuint i,const GLfloat*v)){glVertexAttrib1f(i,v[0]);}API(void,glVertexAttrib2fv,(GLuint i,const GLfloat*v)){glVertexAttrib2f(i,v[0],v[1]);}API(void,glVertexAttrib3fv,(GLuint i,const GLfloat*v)){glVertexAttrib3f(i,v[0],v[1],v[2]);}API(void,glVertexAttrib4fv,(GLuint i,const GLfloat*v)){glVertexAttrib4f(i,v[0],v[1],v[2],v[3]);}
API(void,glVertexAttribI4iv,(GLuint i,const GLint*v)){glVertexAttribI4i(i,v[0],v[1],v[2],v[3]);}API(void,glVertexAttribI4uiv,(GLuint i,const GLuint*v)){glVertexAttribI4ui(i,v[0],v[1],v[2],v[3]);}
// ----- データ -----
API(void,glBufferData,(GLenum t,GLsizeiptr n,const void*d,GLenum u)){DCMD(OP_bufdata,3,d,n);p[0]=t;p[1]=n;p[2]=u;DEND;}
API(void,glBufferSubData,(GLenum t,GLintptr o,GLsizeiptr n,const void*d)){if(n<=0)return;const char*s=d;while(n>0){int k=n>(int)INL?(int)INL:n;DCMD(OP_bufsub,2,s,k);p[0]=t;p[1]=o;s+=k;o+=k;n-=k;}}
static struct{u32 t,acc;int off,len;char*p;}map[4];static struct Blk{u32 n;struct Blk*next;}*mfree;
static char*mblk(u32 n){for(struct Blk**q=&mfree;*q;q=&(*q)->next)if((*q)->n>=n){struct Blk*b=*q;*q=b->next;return(char*)b+16;}struct Blk*b=(void*)mget(n+16);b->n=n;return(char*)b+16;}
API(void*,glMapBufferRange,(GLenum t,GLintptr o,GLsizeiptr n,GLbitfield a)){int i=0;while(i<4&&map[i].p)i++;if(i==4||n<=0)return 0;char*b=mblk((n+65535)&~65535);if(!(a&(GL_MAP_INVALIDATE_RANGE_BIT|GL_MAP_INVALIDATE_BUFFER_BIT))){CMD(OP_getbuf,4);p[0]=t;p[1]=o;p[2]=n;p[3]=(u32)b;fin();}map[i].t=t;map[i].acc=a;map[i].off=o;map[i].len=n;map[i].p=b;return b;}
API(void*,glMapBuffer,(GLenum t,GLenum a)){GLint n=0;glGetBufferParameteriv(t,GL_BUFFER_SIZE,&n);return glMapBufferRange(t,0,n,a==0x88b9?GL_MAP_WRITE_BIT|GL_MAP_INVALIDATE_BUFFER_BIT:3);}
API(void,glFlushMappedBufferRange,(GLenum t,GLintptr o,GLsizeiptr n)){for(int i=0;i<4;i++)if(map[i].p&&map[i].t==t)glBufferSubData(t,map[i].off+o,n,map[i].p+o);}
API(GLboolean,glUnmapBuffer,(GLenum t)){for(int i=0;i<4;i++)if(map[i].p&&map[i].t==t){if(map[i].acc&GL_MAP_WRITE_BIT&&!(map[i].acc&GL_MAP_FLUSH_EXPLICIT_BIT))glBufferSubData(t,map[i].off,map[i].len,map[i].p);struct Blk*b=(struct Blk*)(map[i].p-16);b->next=mfree;mfree=b;map[i].p=0;return 1;}return 0;}
API(void,glGetBufferPointerv,(GLenum t,GLenum q,void**o)){*o=0;for(int i=0;i<4;i++)if(map[i].p&&map[i].t==t)*o=map[i].p;}
static int ua=4,url,uih,usr,usp,usi,pa=4,prl,psr,psp;
API(void,glPixelStorei,(GLenum n,GLint v)){switch(n){case GL_UNPACK_ALIGNMENT:ua=v;break;case GL_UNPACK_ROW_LENGTH:url=v;break;case GL_UNPACK_IMAGE_HEIGHT:uih=v;break;case GL_UNPACK_SKIP_ROWS:usr=v;break;case GL_UNPACK_SKIP_PIXELS:usp=v;break;case GL_UNPACK_SKIP_IMAGES:usi=v;break;case GL_PACK_ALIGNMENT:pa=v;break;case GL_PACK_ROW_LENGTH:prl=v;break;case GL_PACK_SKIP_ROWS:psr=v;break;case GL_PACK_SKIP_PIXELS:psp=v;break;default:return;}CMD(OP_glPixelStorei,2);p[0]=n;p[1]=v;}
static int bpp(u32 f,u32 t){switch(t){case GL_UNSIGNED_SHORT_5_6_5:case GL_UNSIGNED_SHORT_4_4_4_4:case GL_UNSIGNED_SHORT_5_5_5_1:return 2;case GL_UNSIGNED_INT_2_10_10_10_REV:case GL_UNSIGNED_INT_10F_11F_11F_REV:case GL_UNSIGNED_INT_5_9_9_9_REV:case GL_UNSIGNED_INT_24_8:case 0x8367:case 0x8035:return 4;case GL_FLOAT_32_UNSIGNED_INT_24_8_REV:return 8;}int c=1;switch(f){case GL_RG:case GL_RG_INTEGER:case GL_LUMINANCE_ALPHA:c=2;break;case GL_RGB:case GL_RGB_INTEGER:case 0x80e0:c=3;break;case GL_RGBA:case GL_RGBA_INTEGER:case 0x80e1:c=4;}return c*tsz(t);}
static u32 isz(int x,int y,int z,u32 f,u32 t,int al,int rl,int ih,int sp,int sr,int si){if(x<=0||y<=0||z<=0)return 0;int b=bpp(f,t),row=((rl>0?rl:x)*b+al-1)&-al,im=row*(ih>0?ih:y);return si*im+(z-1)*im+(sr+y-1)*row+(sp+x)*b;}
static void timg(int op,u32 t,int l,int in,int xo,int yo,int zo,int x,int y,int z,u32 f,u32 ty,const void*d,int dim){u32 n=isz(x,y,z,f,ty,ua,url,dim==3?uih:0,usp,usr,dim==3?usi:0);if(upbuf){CMD(op,15);p[13]=(u32)d;p[14]=~0u;p[0]=t;p[1]=l;p[2]=in;p[3]=xo;p[4]=yo;p[5]=zo;p[6]=x;p[7]=y;p[8]=z;p[9]=f;p[10]=ty;p[11]=dim;p[12]=0;return;}DCMD(op,13,d,n);p[0]=t;p[1]=l;p[2]=in;p[3]=xo;p[4]=yo;p[5]=zo;p[6]=x;p[7]=y;p[8]=z;p[9]=f;p[10]=ty;p[11]=dim;p[12]=0;DEND;}
API(void,glTexImage2D,(GLenum t,GLint l,GLint in,GLsizei x,GLsizei y,GLint b,GLenum f,GLenum ty,const void*d)){timg(OP_teximg,t,l,in,0,0,0,x,y,1,f,ty,d,2);}API(void,glTexImage3D,(GLenum t,GLint l,GLint in,GLsizei x,GLsizei y,GLsizei z,GLint b,GLenum f,GLenum ty,const void*d)){timg(OP_teximg,t,l,in,0,0,0,x,y,z,f,ty,d,3);}
API(void,glTexSubImage2D,(GLenum t,GLint l,GLint xo,GLint yo,GLsizei x,GLsizei y,GLenum f,GLenum ty,const void*d)){timg(OP_texsub,t,l,0,xo,yo,0,x,y,1,f,ty,d,2);}API(void,glTexSubImage3D,(GLenum t,GLint l,GLint xo,GLint yo,GLint zo,GLsizei x,GLsizei y,GLsizei z,GLenum f,GLenum ty,const void*d)){timg(OP_texsub,t,l,0,xo,yo,zo,x,y,z,f,ty,d,3);}
static void cimg(int op,u32 t,int l,u32 f,int xo,int yo,int zo,int x,int y,int z,int n,const void*d,int dim){DCMD(op,10,d,n);p[0]=t;p[1]=l;p[2]=f;p[3]=xo;p[4]=yo;p[5]=zo;p[6]=x;p[7]=y;p[8]=z;p[9]=dim;DEND;}
API(void,glCompressedTexImage2D,(GLenum t,GLint l,GLenum f,GLsizei x,GLsizei y,GLint b,GLsizei n,const void*d)){cimg(OP_ctex,t,l,f,0,0,0,x,y,1,n,d,2);}API(void,glCompressedTexImage3D,(GLenum t,GLint l,GLenum f,GLsizei x,GLsizei y,GLsizei z,GLint b,GLsizei n,const void*d)){cimg(OP_ctex,t,l,f,0,0,0,x,y,z,n,d,3);}
API(void,glCompressedTexSubImage2D,(GLenum t,GLint l,GLint xo,GLint yo,GLsizei x,GLsizei y,GLenum f,GLsizei n,const void*d)){cimg(OP_ctexsub,t,l,f,xo,yo,0,x,y,1,n,d,2);}API(void,glCompressedTexSubImage3D,(GLenum t,GLint l,GLint xo,GLint yo,GLint zo,GLsizei x,GLsizei y,GLsizei z,GLenum f,GLsizei n,const void*d)){cimg(OP_ctexsub,t,l,f,xo,yo,zo,x,y,z,n,d,3);}
API(void,glCopyTexImage2D,(GLenum t,GLint l,GLenum f,GLint a,GLint b,GLsizei x,GLsizei y,GLint bo)){CMD(OP_copytex,7);p[0]=t;p[1]=l;p[2]=f;p[3]=a;p[4]=b;p[5]=x;p[6]=y;}
static void ctsub(u32 t,int l,int xo,int yo,int zo,int a,int b,int x,int y){CMD(OP_copytexsub,9);p[0]=t;p[1]=l;p[2]=xo;p[3]=yo;p[4]=zo;p[5]=a;p[6]=b;p[7]=x;p[8]=y;}
API(void,glCopyTexSubImage2D,(GLenum t,GLint l,GLint xo,GLint yo,GLint a,GLint b,GLsizei x,GLsizei y)){ctsub(t,l,xo,yo,-1,a,b,x,y);}API(void,glCopyTexSubImage3D,(GLenum t,GLint l,GLint xo,GLint yo,GLint zo,GLint a,GLint b,GLsizei x,GLsizei y)){ctsub(t,l,xo,yo,zo,a,b,x,y);}
static void texp(u32 t,u32 n,float f,int i,int k){CMD(OP_texparam,4);p[0]=t;p[1]=n;p[2]=i;FA(3,f);if(k)p[2]=(int)f;}
API(void,glTexParameterf,(GLenum t,GLenum n,GLfloat v)){texp(t,n,v,0,1);}API(void,glTexParameteri,(GLenum t,GLenum n,GLint v)){texp(t,n,v,v,0);}API(void,glTexParameterfv,(GLenum t,GLenum n,const GLfloat*v)){texp(t,n,*v,0,1);}API(void,glTexParameteriv,(GLenum t,GLenum n,const GLint*v)){texp(t,n,*v,*v,0);}
API(void,glSamplerParameteriv,(GLuint s,GLenum n,const GLint*v)){glSamplerParameteri(s,n,*v);}API(void,glSamplerParameterfv,(GLuint s,GLenum n,const GLfloat*v)){glSamplerParameterf(s,n,*v);}
API(void,glDrawBuffers,(GLsizei n,const GLenum*b)){DCMD(OP_drawbufs,0,b,n*4);}API(void,glDrawBuffer,(GLenum b)){glDrawBuffers(1,&b);}API(void,glReadBuffer,(GLenum b)){CMD(OP_readbuf,1);p[0]=b;}
API(void,glInvalidateFramebuffer,(GLenum t,GLsizei n,const GLenum*a)){DCMD(OP_inval,1,a,n*4);p[0]=t;}API(void,glInvalidateSubFramebuffer,(GLenum t,GLsizei n,const GLenum*a,GLint x,GLint y,GLsizei w_,GLsizei h)){}
API(void,glBlitFramebuffer,(GLint a,GLint b,GLint c,GLint d,GLint e,GLint f,GLint g,GLint h,GLbitfield m,GLenum fl)){CMD(OP_blit,10);p[0]=a;p[1]=b;p[2]=c;p[3]=d;p[4]=e;p[5]=f;p[6]=g;p[7]=h;p[8]=m;p[9]=fl;}
static void clrb(int k,u32 b,int d,const void*v){DCMD(OP_clearbuf,3,v,b==GL_COLOR?16:4);p[0]=k;p[1]=b;p[2]=d;}API(void,glClearBufferfv,(GLenum b,GLint d,const GLfloat*v)){clrb(0,b,d,v);}API(void,glClearBufferiv,(GLenum b,GLint d,const GLint*v)){clrb(1,b,d,v);}API(void,glClearBufferuiv,(GLenum b,GLint d,const GLuint*v)){clrb(2,b,d,v);}
API(void,glReadPixels,(GLint x,GLint y,GLsizei a,GLsizei b,GLenum f,GLenum t,void*o)){u32 n=isz(a,b,1,f,t,pa,prl,0,psp,psr,0);CMD(OP_readpx,9);p[0]=x;p[1]=y;p[2]=a;p[3]=b;p[4]=f;p[5]=t;p[6]=(u32)o;p[7]=n;p[8]=pkbuf!=0;if(!pkbuf)fin();}
API(GLenum,glCheckFramebufferStatus,(GLenum t)){CMD(OP_fbstatus,1);p[0]=t;return fin();}
// ----- 問い合わせ -----
static int getv(int kind,u32 a,u32 b,u32 c,int fl){CMD(OP_getv,5);p[0]=kind;p[1]=a;p[2]=b;p[3]=c;p[4]=fl;return fin();}   // 答えの個数。中身は H.r の 1 番から
static void ints(int n,int*o){for(int i=0;i<n;i++)o[i]=H.r.i[i+2];}
API(GLenum,glGetError,(void)){if(!on)return 0;CMD(OP_getv,5);p[0]=99;p[1]=p[2]=p[3]=p[4]=0;fin();return H.r.i[2];}
API(void,glGetIntegerv,(GLenum n,GLint*o)){ints(getv(0,n,0,0,0),o);}API(void,glGetFloatv,(GLenum n,GLfloat*o)){ints(getv(0,n,0,0,1),(int*)o);}API(void,glGetBooleanv,(GLenum n,GLboolean*o)){int k=getv(0,n,0,0,0);for(int i=0;i<k;i++)o[i]=H.r.i[i+2]!=0;}
API(void,glGetInteger64v,(GLenum n,GLint64*o)){int k=getv(0,n,0,0,1);for(int i=0;i<k;i++)o[i]=(GLint64)H.r.f[i+2];}API(void,glGetIntegeri_v,(GLenum n,GLuint i,GLint*o)){ints(getv(1,n,i,0,0),o);}API(void,glGetInteger64i_v,(GLenum n,GLuint i,GLint64*o)){if(getv(1,n,i,0,0))*o=H.r.i[2];}
API(GLboolean,glIsEnabled,(GLenum c)){getv(2,c,0,0,0);return H.r.i[2];}
API(void,glGetBufferParameteriv,(GLenum t,GLenum n,GLint*o)){ints(getv(3,t,n,0,0),o);}API(void,glGetBufferParameteri64v,(GLenum t,GLenum n,GLint64*o)){if(getv(3,t,n,0,0))*o=H.r.i[2];}
API(void,glGetFramebufferAttachmentParameteriv,(GLenum t,GLenum a,GLenum n,GLint*o)){ints(getv(4,t,a,n,0),o);}API(void,glGetRenderbufferParameteriv,(GLenum t,GLenum n,GLint*o)){ints(getv(5,t,n,0,0),o);}
API(void,glGetTexParameteriv,(GLenum t,GLenum n,GLint*o)){ints(getv(6,t,n,0,0),o);}API(void,glGetTexParameterfv,(GLenum t,GLenum n,GLfloat*o)){ints(getv(6,t,n,0,1),(int*)o);}API(void,glGetSamplerParameteriv,(GLuint t,GLenum n,GLint*o)){ints(getv(7,t,n,0,0),o);}API(void,glGetSamplerParameterfv,(GLuint t,GLenum n,GLfloat*o)){ints(getv(7,t,n,0,1),(int*)o);}
API(void,glGetProgramiv,(GLuint g,GLenum n,GLint*o)){ints(getv(8,g,n,0,0),o);}API(void,glGetShaderiv,(GLuint g,GLenum n,GLint*o)){ints(getv(9,g,n,0,0),o);}
API(void,glGetVertexAttribiv,(GLuint i,GLenum n,GLint*o)){ints(getv(10,i,n,0,0),o);}API(void,glGetVertexAttribfv,(GLuint i,GLenum n,GLfloat*o)){ints(getv(10,i,n,0,1),(int*)o);}API(void,glGetVertexAttribIiv,(GLuint i,GLenum n,GLint*o)){glGetVertexAttribiv(i,n,o);}API(void,glGetVertexAttribIuiv,(GLuint i,GLenum n,GLuint*o)){glGetVertexAttribiv(i,n,(GLint*)o);}
API(void,glGetVertexAttribPointerv,(GLuint i,GLenum n,void**o)){if(i<16&&!vao&&cl&1u<<i){*o=(void*)at_[i].ptr;return;}getv(11,i,0,0,0);*o=(void*)H.r.u[2];}
API(void,glGetQueryiv,(GLenum t,GLenum n,GLint*o)){getv(12,t,0,0,0);*o=H.r.i[2];}API(void,glGetQueryObjectuiv,(GLuint q,GLenum n,GLuint*o)){{CMD(OP_query,2);p[0]=q;p[1]=n;}fin();*o=H.r.u[2];}
API(void,glGetUniformfv,(GLuint g,GLint l,GLfloat*o)){ints(getv(13,g,l,0,1),(int*)o);}API(void,glGetUniformiv,(GLuint g,GLint l,GLint*o)){ints(getv(13,g,l,0,0),o);}API(void,glGetUniformuiv,(GLuint g,GLint l,GLuint*o)){ints(getv(13,g,l,0,0),(int*)o);}
API(void,glGetActiveUniformBlockiv,(GLuint g,GLuint b,GLenum n,GLint*o)){ints(getv(14,g,b,n,0),o);}API(void,glGetActiveUniformsiv,(GLuint g,GLsizei k,const GLuint*ix,GLenum n,GLint*o)){for(int i=0;i<k;i++){getv(15,g,ix[i],n,0);o[i]=H.r.i[2];}}
API(void,glGetInternalformativ,(GLenum t,GLenum f,GLenum n,GLsizei c,GLint*o)){int k=getv(16,t,f,n,0);ints(k<c?k:c,o);}
API(void,glGetAttachedShaders,(GLuint g,GLsizei m,GLsizei*c,GLuint*o)){int k=getv(17,g,0,0,0);if(k>m)k=m;ints(k,(int*)o);if(c)*c=k;}
API(void,glGetShaderPrecisionFormat,(GLenum s,GLenum t,GLint*r,GLint*q)){getv(18,s,t,0,0);ints(2,r);*q=H.r.i[4];}
static int str(int k,u32 a,u32 b){{CMD(OP_getstr,3);p[0]=k;p[1]=a;p[2]=b;}return fin();}static void outs(GLsizei m,GLsizei*l,char*o){int n=zlen(H.r.c+20);if(m<=0){if(l)*l=n;return;}if(n>m-1)n=m-1;__builtin_memcpy(o,H.r.c+20,n);o[n]=0;if(l)*l=n;}
API(const GLubyte*,glGetString,(GLenum n)){static char b[5][6000];int i=n==GL_VENDOR?0:n==GL_RENDERER?1:n==GL_VERSION?2:n==GL_EXTENSIONS?3:4;if(!on)return 0;if(!b[i][0]){str(0,n,0);zcpy(b[i],H.r.c+20,5999);}return(GLubyte*)b[i];}
API(const GLubyte*,glGetStringi,(GLenum n,GLuint i)){static char b[256][64];if(i>255)return 0;if(!b[i][0]){str(1,n,i);zcpy(b[i],H.r.c+20,63);}return(GLubyte*)b[i];}
API(void,glGetShaderInfoLog,(GLuint s,GLsizei m,GLsizei*l,GLchar*o)){str(2,s,0);outs(m,l,o);}API(void,glGetProgramInfoLog,(GLuint s,GLsizei m,GLsizei*l,GLchar*o)){str(3,s,0);outs(m,l,o);}API(void,glGetShaderSource,(GLuint s,GLsizei m,GLsizei*l,GLchar*o)){str(4,s,0);outs(m,l,o);}
static void act(int k,u32 g,u32 i,GLsizei m,GLsizei*l,GLint*z,GLenum*t,char*o){str(k,g,i);if(z)*z=H.r.i[2];if(t)*t=H.r.i[3];outs(m,l,o);}
API(void,glGetActiveAttrib,(GLuint g,GLuint i,GLsizei m,GLsizei*l,GLint*z,GLenum*t,GLchar*o)){act(5,g,i,m,l,z,t,o);}API(void,glGetActiveUniform,(GLuint g,GLuint i,GLsizei m,GLsizei*l,GLint*z,GLenum*t,GLchar*o)){act(6,g,i,m,l,z,t,o);}API(void,glGetTransformFeedbackVarying,(GLuint g,GLuint i,GLsizei m,GLsizei*l,GLsizei*z,GLenum*t,GLchar*o)){act(7,g,i,m,l,z,t,o);}API(void,glGetActiveUniformBlockName,(GLuint g,GLuint i,GLsizei m,GLsizei*l,GLchar*o)){act(8,g,i,m,l,0,0,o);}
// ----- 待ち合わせ、使われないもの -----
static char syn;API(GLsync,glFenceSync,(GLenum c,GLbitfield f)){return(GLsync)&syn;}API(GLboolean,glIsSync,(GLsync s)){return s==(GLsync)&syn;}API(void,glDeleteSync,(GLsync s)){}API(GLenum,glClientWaitSync,(GLsync s,GLbitfield f,GLuint64 t)){{CMD(OP_finish,0);}fin();return GL_CONDITION_SATISFIED;}API(void,glWaitSync,(GLsync s,GLbitfield f,GLuint64 t)){}
API(void,glGetSynciv,(GLsync s,GLenum n,GLsizei c,GLsizei*l,GLint*o)){if(c>0)*o=n==GL_SYNC_STATUS?GL_SIGNALED:n==GL_OBJECT_TYPE?GL_SYNC_FENCE:0;if(l)*l=1;}
API(void,glReleaseShaderCompiler,(void)){}API(void,glShaderBinary,(GLsizei n,const GLuint*s,GLenum f,const void*b,GLsizei l)){}API(void,glGetProgramBinary,(GLuint g,GLsizei m,GLsizei*l,GLenum*f,void*b)){if(l)*l=0;}API(void,glProgramBinary,(GLuint g,GLenum f,const void*b,GLsizei l)){}API(void,glProgramParameteri,(GLuint g,GLenum n,GLint v)){}
API(void,glClearDepth,(double d)){glClearDepthf(d);}API(void,glDepthRange,(double n,double f)){glDepthRangef(n,f);}API(void,glPolygonMode,(GLenum a,GLenum b)){}API(void,glPointSize,(float s)){}
// ----- 窓とのつながり ----- win は gfx や SDL2 の窓 (mods/gfx.c の W)。samples は輪郭をなめらかにする度合い (0、2、4、8)
EXPORT("neo9ShaderSource") void neo9ShaderSource(GLuint s,const GLchar*v){glShaderSource(s,1,&v,0);}
EXPORT("gl_open") int gl_open(void*win,int W,int h,int samples){if(on)return 0;if(!H.ring){long a=__builtin_wasm_memory_grow(0,RW*4>>16);if(a<0)return-E_MemFul;H.ring=(u32*)(a<<16);}H.magic=0x334c474e;H.words=RW;H.head=H.tail=0;H.done=H.swaps=H.shown=H.sleep=H.lost=H.frames=0;H.w=W;H.h=h;H.samples=samples&255;H.rsv[0]=samples>>8;w=lim=base=H.ring;at=0;int r=F_GL(win,&H);if(r<0)return r;on=1;gwin=win;return 0;}
// 出来上がった絵を出す。sync: 画面のコマに合わせる。GPU 係が 2 枚遅れていたら待つ。ov: 上に重ねる 2D の絵 (W×h、0 なら前のまま、-1 ならなし)
EXPORT("gl_swap") void gl_swap(int sync,int W,int h,void*ov){{CMD(OP_swap,4);p[0]=sync;p[1]=W;p[2]=h;p[3]=(u32)ov;}H.swaps++;pub();for(;;){int s=__atomic_load_n(&H.shown,__ATOMIC_SEQ_CST);if(H.swaps-s<2)break;waiton(&H.shown,s);chk();}F_ID();}
EXPORT("gl_close") void gl_close(void){if(!on)return;fin();__atomic_add_fetch(&H.rsv[1],1,__ATOMIC_SEQ_CST);/* 古い GPU 係に、もう読まないよう伝える */F_GL(gwin,0);on=0;w=lim=0;vao=abuf=upbuf=pkbuf=el0=cl=en0=0;for(int i=0;i<K_N;i++)nid[i]=nf[i]=0;if(elv)__builtin_memset(elv,0,nel*4);ua=pa=4;url=uih=usr=usp=usi=prl=psr=psp=0;}
#define T_(r,n,a,c) r(*n)a;
typedef struct{GL_FUNCS(T_)}GlApi;static GlApi A;
EXPORT("api") const GlApi*api(void){
#define SET(r,n,a,c) A.n=n;
  GL_FUNCS(SET) return&A;}
