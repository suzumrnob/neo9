// wgpu: 標準の webgpu.h の副プログラム (#include <webgpu/webgpu.h>、cc x.c -lwebgpu)。
// しくみは gl と同じ。命令をこのプロセスのメモリーの中の輪に書き、GPU 係 (wgpu.js、別のスレッド) が読んで、ブラウザーの WebGPU に渡す。
// 物を作る命令も、番号をこちらで決めて渡すだけなので待たない。待つのは、答えが要るとき (地図 = map、作業の終わり) だけ
#include <os9.h>
#include <webgpu/webgpu.h>
#include <webgpu/neo9.h>
#define EXP(r,n,a) EXPORT(#n) r n a
#define API(r,n,a) EXP(r,n,a)
SYS("F$GL") int F_GL(void*win,void*ctl);
#define RW (2u<<20)                                    // 輪の大きさ (4 バイト単位): 8MB
#define INL (1u<<20)
typedef struct{u32 id;int ref;u32 k;WGPUFlags use;u64 size;u32 w,h,d,mips,samples,fmt,dim,vdim;int mapped;char*map;u32 moff,mlen;void*p;}Obj;      // id は必ず先頭
#include "wgpu_auto.h"
enum{OP_skip,OP_sync,OP_device,OP_devdel,OP_queue,OP_mkbuf,OP_map,OP_unmap,OP_wbuf,OP_wtex,OP_mkshader,OP_mktex,OP_mkview,OP_work,OP_popscope,OP_pipeasync,OP_info,OP_surf,OP_surfcfg,OP_surfget,OP_present,OP_del,OP_destroy,OP_poll,
#define X(o) o,
WG_OPS(X) OP_N};
// ----- GPU 係と分け合う場所 (wgpu.js と同じ並び) -----
static struct{u32 magic,*ring,words,head,tail;int sleep;int swaps,shown;int done,w,h,samples,lost,frames,rsv[2];union{u32 u[4096];int i[4096];char c[16384];}r;int en,eseen,ekind,elen;char e[8192];} H;
#define AT __attribute__((target("atomics")))
AT static void waiton(void*p,int v,long long ns){__builtin_wasm_memory_atomic_wait32((int*)p,v,ns);}AT static void wake(void*p){__builtin_wasm_memory_atomic_notify((int*)p,1);}
static int on;static u32*w,at,*scr,sp;static Obj*dev;
static WGPUUncapturedErrorCallbackInfo ucb;static WGPUDeviceLostCallbackInfo lcb;
static u32 zl(const char*s){const char*e=s;while(*e)e++;return e-s;}
static void say(const char*m,u32 n){I_Write(2,m,n);}static void die_(const char*m){say(m,zl(m));F_Exit(0x101);}
static u32*mget(u32 n){static u32*top,*end;n=(n+15)&~15;if((char*)top+n>(char*)end){u32 pg=(n+0x3ffff)>>16;long a=__builtin_wasm_memory_grow(0,pg);if(a<0)die_("wgpu: memory full\n");top=(u32*)(a<<16);end=(u32*)((a+pg)<<16);}u32*r=top;top+=n/4;return r;}
struct Blk{struct Blk*next;u32 n;u32 pad[2];};static struct Blk*mfree;
static void*get(u32 n){n=n<240?240:n;for(struct Blk**q=&mfree;*q;q=&(*q)->next)if((*q)->n>=n&&(*q)->n<=n*2+4096){struct Blk*b=*q;*q=b->next;return b+1;}struct Blk*b=(void*)mget(n+16);b->n=n;return b+1;}
static void put(void*p){if(!p)return;struct Blk*b=(struct Blk*)p-1;b->next=mfree;mfree=b;}
#define zero(p,n) __builtin_memset(p,0,n)
static WGPUStringView sv(const char*s,u32 n){WGPUStringView v={s,n};return v;}
// 使い方の間違いの知らせ。受け取る関数がなければ、端末に出す
static void errs(void);static int keepe;static u32 kept;static char keptm[2048];
// neo9_error: 初めに呼ぶと、まちがいを端末に出さずに覚えるようになる。あれば out に写して長さを返す (ほかの言語が、自分の言葉で伝えるため)
API(int,neo9_error,(char*out,int n)){keepe=1;errs();int k=kept<(u32)n?(int)kept:n;for(int i=0;i<k;i++)out[i]=keptm[i];kept=0;return k;}
static void errs(void){int n=__atomic_load_n(&H.en,__ATOMIC_SEQ_CST);if(n==H.eseen)return;H.eseen=n;static int in;if(in)return;in=1;if(ucb.callback)ucb.callback((WGPUDevice const*)&dev,(WGPUErrorType)H.ekind,sv(H.e,H.elen),ucb.userdata1,ucb.userdata2);else if(keepe){if(!kept){u32 k=H.elen<sizeof keptm?H.elen:sizeof keptm;for(u32 i=0;i<k;i++)keptm[i]=((char*)H.e)[i];kept=k;}}else{say("wgpu: ",6);say(H.e,H.elen);say("\n",1);}in=0;}
static void chk(void){F_ID();if(H.lost==1){H.lost=2;if(lcb.callback)lcb.callback((WGPUDevice const*)&dev,WGPUDeviceLostReason_Unknown,sv("the GPU device was lost",23),lcb.userdata1,lcb.userdata2);else die_("wgpu: the GPU device was lost\n");}}
static void pub(void){__atomic_store_n(&H.head,at,__ATOMIC_SEQ_CST);if(__atomic_load_n(&H.sleep,__ATOMIC_SEQ_CST))wake(&H.head);}
static u32*room(u32 n){u32*e=H.ring+RW,sk=w+n>e?e-w:0;for(;;){u32 t=__atomic_load_n(&H.tail,__ATOMIC_SEQ_CST);if(RW-(at-t)>=n+sk)break;pub();waiton(&H.tail,t,50000000);chk();}if(sk){*w=OP_skip|(sk-1)<<10;at+=sk;w=H.ring;}if(w==e)w=H.ring;return w;}
static u32 pend;static void adv(u32 n){w+=n;at+=n;pend+=n;if(pend>4096){pend=0;pub();}}
static u32*cbeg(u32 op,u32 n){if(!on)die_("wgpu: request an adapter first\n");scr[0]=op;sp=n+1;return scr+1;}
static void cend(void){u32*p=room(sp);__builtin_memcpy(p,scr,sp*4);*p|=(sp-1)<<10;adv(sp);}
static int fin(void){static int q;u32*p=cbeg(OP_sync,1);p[0]=++q;cend();pub();for(int d;(d=__atomic_load_n(&H.done,__ATOMIC_SEQ_CST))!=q;){waiton(&H.done,d,50000000);chk();}return H.r.i[0];}
static u32 grow(u32 bytes){u32 o=sp;sp+=(bytes+3)>>2;if(sp>RW/2)die_("wgpu: descriptor too large\n");return o;}
static u32 blob(const void*s,u32 n){if(!s||!n)return 0;u32 o=grow(n);__builtin_memcpy(scr+o,s,n);return o;}
static u32 oid(const void*o){return o?*(const u32*)o:0;}
static u32 objs(void*const*o,u32 n){if(!n)return 0;u32 k=grow(n*4);for(u32 i=0;i<n;i++)scr[k+i]=oid(o[i]);return k;}
static u32 svl(WGPUStringView s){return!s.data?0:s.length==WGPU_STRLEN?zl(s.data):s.length;}static u32 strv(WGPUStringView s){return blob(s.data,svl(s));}
// 構造体を、指している先もふくめて輪に写す。番地は「命令の先頭からの位置」に書きかえる
static u32 cps(const void*s,int id);
static void fix(u32 o,int id){for(const Fld*f=ST[id].f;f->k;f++){u32*q=scr+o+f->off/4,v=*q;if(!v&&f->k!='s')continue;u32 n=f->cnt<0?1:scr[o+f->cnt/4];switch(f->k){case's':{WGPUStringView z={(char*)q[0],q[1]};u32 l=svl(z);if(!z.data)q[1]=q[1]==WGPU_STRLEN?~0u:0;else{u32 b=blob(z.data,l);q=scr+o+f->off/4;q[0]=b;q[1]=l;}break;}
  case'H':*q=*(u32*)v;break;case'C':{int c=chain(((WGPUChainedStruct*)v)->sType);*q=c<0?0:cps((void*)v,c);break;}case'V':*q=blob((void*)v,n*f->x);break;case'O':*q=objs((void*)v,n);break;case'A':{int z=ST[f->x].size;if(f->cnt>=0&&!n){*q=0;break;}u32 b=grow(n*z);*q=b;__builtin_memcpy(scr+b,(void*)v,n*z);for(u32 i=0;i<n;i++)fix(b+i*z/4,f->x);break;}default:*q=0;}}}
static u32 cps(const void*s,int id){if(!s)return 0;u32 o=grow(ST[id].size);__builtin_memcpy(scr+o,s,ST[id].size);fix(o,id);return o;}
// ----- 物 ----- 番号はこちらで決める。だれも使わなくなったら番号を返す (GPU の側は、使い終わりしだいブラウザーが片付ける)
static u32 nid,*fre,nf,cf;static Obj*ofree;
static Obj*mk(u32 k){Obj*o=ofree;if(o)ofree=o->p;else o=(void*)mget(sizeof*o);zero(o,sizeof*o);o->id=nf?fre[--nf]:++nid;o->ref=1;o->k=k;return o;}
static void ref(Obj*o){if(o)o->ref++;}
static void rel(Obj*o){if(!o||--o->ref>0||o->k==K_Instance||o->k==K_Adapter||o->k==K_Queue)return;if(on){u32*p=cbeg(OP_del,1);p[0]=o->id;cend();}if(nf==cf){u32 c=cf?cf*2:256,*q=mget(c*4);__builtin_memcpy(q,fre,nf*4);fre=q;cf=c;}fre[nf++]=o->id;put(o->map);if(o==dev)dev=0;o->p=ofree;ofree=o;}
WG_AUTO
WG_REFS
// ----- 待ちもの (WGPUFuture) -----
enum{F_ADAPTER=1,F_DEVICE,F_MAP,F_WORK,F_POP,F_CPIPE,F_RPIPE,F_INFO,F_LOST};
typedef struct Fut{int done,st;struct Fut*next;u64 id;int t,mode,fired;void*cb,*u1,*u2;Obj*o;}Fut;static Fut*futs;static u64 fid;
static Fut*fut(int t,int mode,void*cb,void*a,void*b,Obj*o){Fut*f=get(sizeof*f);zero(f,sizeof*f);f->id=++fid;f->t=t;f->mode=mode;f->cb=cb;f->u1=a;f->u2=b;f->o=o;Fut**q=&futs;while(*q)q=&(*q)->next;*q=f;return f;}
static void fire(Fut*f){f->fired=1;WGPUStringView m={0,0};void*a=f->u1,*b=f->u2;int st=f->st;if(st!=1&&H.elen)m=sv(H.e,H.elen);if(!f->cb)return;switch(f->t){
  case F_ADAPTER:((WGPURequestAdapterCallback)f->cb)(st,(void*)f->o,st==1?m:sv("WebGPU is not available",23),a,b);break;case F_DEVICE:((WGPURequestDeviceCallback)f->cb)(st,(void*)f->o,m,a,b);break;
  case F_MAP:if(f->o)f->o->mapped=st==1?2:0;((WGPUBufferMapCallback)f->cb)(st,m,a,b);break;case F_WORK:((WGPUQueueWorkDoneCallback)f->cb)(st,m,a,b);break;
  case F_POP:((WGPUPopErrorScopeCallback)f->cb)(WGPUPopErrorScopeStatus_Success,st,st==WGPUErrorType_NoError?sv(0,0):m,a,b);break;
  case F_CPIPE:((WGPUCreateComputePipelineAsyncCallback)f->cb)(st,st==1?(void*)f->o:0,m,a,b);break;case F_RPIPE:((WGPUCreateRenderPipelineAsyncCallback)f->cb)(st,st==1?(void*)f->o:0,m,a,b);break;
  case F_INFO:{WGPUCompilationMessage g={0};WGPUCompilationInfo i={0};g.type=WGPUCompilationMessageType_Error;g.message=m;if(st==2){i.messageCount=1;i.messages=&g;}((WGPUCompilationInfoCallback)f->cb)(WGPUCompilationInfoRequestStatus_Success,&i,a,b);break;}}}
static int isdone(Fut*f){return __atomic_load_n(&f->done,__ATOMIC_SEQ_CST);}
static int pump(int any){int n=0;for(Fut*f=futs,*x;f;f=x){x=f->next;if(!f->fired&&isdone(f)&&(any||f->mode!=WGPUCallbackMode_WaitAnyOnly)){fire(f);n++;x=futs;}}for(Fut**q=&futs;*q;){Fut*f=*q;if(f->fired){*q=f->next;put(f);}else q=&f->next;}return n;}
static WGPUFuture ret(Fut*f){WGPUFuture r={f->id};if(isdone(f)&&f->mode==WGPUCallbackMode_AllowSpontaneous){fire(f);pump(0);}return r;}
API(void,wgpuInstanceProcessEvents,(WGPUInstance i)){if(on)pub();chk();errs();pump(0);}
API(WGPUWaitStatus,wgpuInstanceWaitAny,(WGPUInstance inst,size_t n,WGPUFutureWaitInfo*v,uint64_t ns)){double end=F_Tick()+ns/1e6;if(on)pub();for(;;){int k=0;Fut*w1=0;for(size_t i=0;i<n;i++){v[i].completed=0;Fut*f=futs;while(f&&f->id!=v[i].future.id)f=f->next;if(!f)v[i].completed=1,k++;else if(isdone(f)){if(!f->fired)fire(f);v[i].completed=1;k++;}else w1=f;}if(k||!n){pump(0);errs();return WGPUWaitStatus_Success;}
  double l=end-F_Tick();if(l<=0)return WGPUWaitStatus_TimedOut;waiton(&w1->done,0,l>50?50000000:(long long)(l*1e6));chk();}}
// ----- 始まり -----
static Obj inst_,adp_,que_;static WGPULimits lim;
API(WGPUInstance,wgpuCreateInstance,(WGPUInstanceDescriptor const*d)){inst_.k=K_Instance;inst_.ref=1<<30;return(void*)&inst_;}
API(void,wgpuGetInstanceFeatures,(WGPUSupportedInstanceFeatures*f)){static const WGPUInstanceFeatureName a[]={WGPUInstanceFeatureName_TimedWaitAny};f->featureCount=1;f->features=a;}API(WGPUStatus,wgpuGetInstanceLimits,(WGPUInstanceLimits*l)){l->timedWaitAnyMaxCount=64;return WGPUStatus_Success;}API(WGPUBool,wgpuHasInstanceFeature,(WGPUInstanceFeatureName f)){return f==WGPUInstanceFeatureName_TimedWaitAny;}API(void,wgpuSupportedInstanceFeaturesFreeMembers,(WGPUSupportedInstanceFeatures f)){}
API(void,wgpuInstanceGetWGSLLanguageFeatures,(WGPUInstance i,WGPUSupportedWGSLLanguageFeatures*f)){f->featureCount=0;f->features=0;}API(WGPUBool,wgpuInstanceHasWGSLLanguageFeature,(WGPUInstance i,WGPUWGSLLanguageFeatureName f)){return 0;}API(void,wgpuSupportedWGSLLanguageFeaturesFreeMembers,(WGPUSupportedWGSLLanguageFeatures f)){}
// 答えの場所: r.i[0]=数 そのあと機能の番号、r.c+2048 に限度、r.c+4096 から名前が 4 つ (256 バイトずつ)
static int start(void){if(on)return 1;if(!H.ring){H.ring=mget(RW*4);scr=mget(RW*2);}H.magic=0x55504757;H.words=RW;w=H.ring;at=0;H.head=H.tail=0;H.done=H.sleep=H.swaps=H.shown=0;if(F_GL(0,&H)<0)return 0;on=1;return 1;}
API(WGPUFuture,wgpuInstanceRequestAdapter,(WGPUInstance i,WGPURequestAdapterOptions const*o,WGPURequestAdapterCallbackInfo c)){int ok=start();adp_.k=K_Adapter;adp_.ref=1<<30;Fut*f=fut(F_ADAPTER,c.mode,c.callback,c.userdata1,c.userdata2,ok?&adp_:0);f->st=ok?1:WGPURequestAdapterStatus_Unavailable;f->done=1;return ret(f);}
static struct{u32 n;WGPUFeatureName f[60];}fa,fd;static char names[4][256];
static void feat(void){if(fa.n||!on)return;u32*p=cbeg(OP_info,1);p[0]=0;cend();fin();fa.n=H.r.i[1];for(u32 i=0;i<fa.n;i++)fa.f[i]=H.r.i[2+i];lim=*(WGPULimits*)(H.r.c+2048);lim.nextInChain=0;__builtin_memcpy(names,H.r.c+4096,1024);}
API(void,wgpuAdapterGetFeatures,(WGPUAdapter a,WGPUSupportedFeatures*f)){feat();f->featureCount=fa.n;f->features=fa.f;}API(void,wgpuDeviceGetFeatures,(WGPUDevice a,WGPUSupportedFeatures*f)){f->featureCount=fd.n;f->features=fd.f;}API(void,wgpuSupportedFeaturesFreeMembers,(WGPUSupportedFeatures f)){}
API(WGPUBool,wgpuAdapterHasFeature,(WGPUAdapter a,WGPUFeatureName f)){feat();for(u32 i=0;i<fa.n;i++)if(fa.f[i]==f)return 1;return 0;}API(WGPUBool,wgpuDeviceHasFeature,(WGPUDevice a,WGPUFeatureName f)){for(u32 i=0;i<fd.n;i++)if(fd.f[i]==f)return 1;return 0;}
static WGPUStatus limits(WGPULimits*l){feat();void*n=l->nextInChain;*l=lim;l->nextInChain=n;return WGPUStatus_Success;}API(WGPUStatus,wgpuAdapterGetLimits,(WGPUAdapter a,WGPULimits*l)){return limits(l);}static WGPULimits dlim;API(WGPUStatus,wgpuDeviceGetLimits,(WGPUDevice a,WGPULimits*l)){void*n=l->nextInChain;*l=dlim;l->nextInChain=n;return WGPUStatus_Success;}
static WGPUStatus info(WGPUAdapterInfo*i){feat();void*n=i->nextInChain;zero(i,sizeof*i);i->nextInChain=n;i->vendor=sv(names[0],zl(names[0]));i->architecture=sv(names[1],zl(names[1]));i->device=sv(names[2],zl(names[2]));i->description=sv(names[3],zl(names[3]));i->backendType=WGPUBackendType_WebGPU;i->adapterType=WGPUAdapterType_Unknown;return WGPUStatus_Success;}
API(WGPUStatus,wgpuAdapterGetInfo,(WGPUAdapter a,WGPUAdapterInfo*i)){return info(i);}API(WGPUStatus,wgpuDeviceGetAdapterInfo,(WGPUDevice a,WGPUAdapterInfo*i)){return info(i);}API(void,wgpuAdapterInfoFreeMembers,(WGPUAdapterInfo i)){}
API(WGPUFuture,wgpuAdapterRequestDevice,(WGPUAdapter a,WGPUDeviceDescriptor const*d,WGPURequestDeviceCallbackInfo c)){feat();static const WGPUDeviceDescriptor none={0};if(!d)d=&none;Fut*f=fut(F_DEVICE,c.mode,c.callback,c.userdata1,c.userdata2,0);f->st=WGPURequestDeviceStatus_Error;f->done=1;
  if(dev){const char*m="only one device can be open";H.elen=zl(m);__builtin_memcpy(H.e,m,H.elen);return ret(f);}Obj*o=mk(K_Device);que_.id=mk(K_Queue)->id;que_.k=K_Queue;que_.ref=1<<30;u32*p=cbeg(OP_device,5);p[0]=o->id;p[1]=que_.id;p[2]=d->requiredFeatureCount;p[3]=blob(d->requiredFeatures,d->requiredFeatureCount*4);p[4]=cps(d->requiredLimits,S_Limits);cend();fin();
  if(H.r.i[1]==1){f->st=WGPURequestDeviceStatus_Success;f->o=dev=o;ucb=d->uncapturedErrorCallbackInfo;lcb=d->deviceLostCallbackInfo;fd.n=H.r.i[2];for(u32 i=0;i<fd.n;i++)fd.f[i]=H.r.i[3+i];dlim=*(WGPULimits*)(H.r.c+2048);dlim.nextInChain=0;}else H.eseen=H.en;return ret(f);}
API(WGPUQueue,wgpuDeviceGetQueue,(WGPUDevice d)){return(void*)&que_;}API(void,wgpuDeviceDestroy,(WGPUDevice d)){u32*p=cbeg(OP_devdel,1);p[0]=oid(d);cend();fin();dev=0;}API(WGPUFuture,wgpuDeviceGetLostFuture,(WGPUDevice d)){WGPUFuture r={fut(F_LOST,WGPUCallbackMode_WaitAnyOnly,0,0,0,0)->id};return r;}
API(WGPUFuture,wgpuDevicePopErrorScope,(WGPUDevice d,WGPUPopErrorScopeCallbackInfo c)){Fut*f=fut(F_POP,c.mode,c.callback,c.userdata1,c.userdata2,0);u32*p=cbeg(OP_popscope,2);p[0]=oid(d);p[1]=(u32)f;cend();pub();return ret(f);}
API(WGPUFuture,wgpuDeviceCreateComputePipelineAsync,(WGPUDevice d,WGPUComputePipelineDescriptor const*s,WGPUCreateComputePipelineAsyncCallbackInfo c)){Obj*o=mk(K_ComputePipeline);Fut*f=fut(F_CPIPE,c.mode,c.callback,c.userdata1,c.userdata2,o);u32*p=cbeg(OP_pipeasync,5);p[0]=o->id;p[1]=oid(d);p[2]=(u32)f;p[3]=0;p[4]=cps(s,S_ComputePipelineDescriptor);cend();pub();return ret(f);}
API(WGPUFuture,wgpuDeviceCreateRenderPipelineAsync,(WGPUDevice d,WGPURenderPipelineDescriptor const*s,WGPUCreateRenderPipelineAsyncCallbackInfo c)){Obj*o=mk(K_RenderPipeline);Fut*f=fut(F_RPIPE,c.mode,c.callback,c.userdata1,c.userdata2,o);u32*p=cbeg(OP_pipeasync,5);p[0]=o->id;p[1]=oid(d);p[2]=(u32)f;p[3]=1;p[4]=cps(s,S_RenderPipelineDescriptor);cend();pub();return ret(f);}
// ----- シェーダー -----
API(WGPUShaderModule,wgpuDeviceCreateShaderModule,(WGPUDevice d,WGPUShaderModuleDescriptor const*s)){Obj*o=mk(K_ShaderModule);const WGPUChainedStruct*c=s->nextInChain;while(c&&c->sType!=WGPUSType_ShaderSourceWGSL)c=c->next;if(!c)say("wgpu: only WGSL shaders (convert SPIR-V with spv2wgsl)\n",55);u32*p=cbeg(OP_mkshader,3);p[0]=o->id;p[1]=oid(d);p[2]=cps(s,S_ShaderModuleDescriptor);cend();return(void*)o;}
API(WGPUFuture,wgpuShaderModuleGetCompilationInfo,(WGPUShaderModule m,WGPUCompilationInfoCallbackInfo c)){Fut*f=fut(F_INFO,c.mode,c.callback,c.userdata1,c.userdata2,0);u32*p=cbeg(OP_info,2);p[0]=oid(m);p[1]=(u32)f;cend();pub();return ret(f);}
// ----- バッファー ----- map した中身は、このプロセスのメモリーに写したもの
API(WGPUBuffer,wgpuDeviceCreateBuffer,(WGPUDevice d,WGPUBufferDescriptor const*s)){Obj*o=mk(K_Buffer);o->size=s->size;o->use=s->usage;u32*p=cbeg(OP_mkbuf,3);p[0]=o->id;p[1]=oid(d);p[2]=cps(s,S_BufferDescriptor);cend();if(s->mappedAtCreation){o->mapped=3;o->mlen=s->size;o->map=get(s->size);zero(o->map,s->size);}return(void*)o;}
API(void,wgpuBufferDestroy,(WGPUBuffer b)){u32*p=cbeg(OP_destroy,1);p[0]=oid(b);cend();}API(uint64_t,wgpuBufferGetSize,(WGPUBuffer b)){return((Obj*)b)->size;}API(WGPUBufferUsage,wgpuBufferGetUsage,(WGPUBuffer b)){return((Obj*)b)->use;}API(WGPUBufferMapState,wgpuBufferGetMapState,(WGPUBuffer b)){int m=((Obj*)b)->mapped;return!m?WGPUBufferMapState_Unmapped:m==1?WGPUBufferMapState_Pending:WGPUBufferMapState_Mapped;}
API(WGPUFuture,wgpuBufferMapAsync,(WGPUBuffer b,WGPUMapMode m,size_t off,size_t n,WGPUBufferMapCallbackInfo c)){Obj*o=(void*)b;if(n==WGPU_WHOLE_MAP_SIZE)n=o->size-off;put(o->map);o->map=get(n);o->moff=off;o->mlen=n;o->mapped=1;o->w=m==WGPUMapMode_Write;if(o->w)zero(o->map,n);Fut*f=fut(F_MAP,c.mode,c.callback,c.userdata1,c.userdata2,o);u32*p=cbeg(OP_map,6);p[0]=o->id;p[1]=(u32)m;p[2]=off;p[3]=n;p[4]=(u32)o->map;p[5]=(u32)f;cend();pub();return ret(f);}
static void*range(WGPUBuffer b,size_t off,size_t n){Obj*o=(void*)b;if(o->mapped<2||off<o->moff||(n!=WGPU_WHOLE_MAP_SIZE&&off-o->moff+n>o->mlen))return 0;return o->map+(off-o->moff);}
API(void*,wgpuBufferGetMappedRange,(WGPUBuffer b,size_t o,size_t n)){return range(b,o,n);}API(void const*,wgpuBufferGetConstMappedRange,(WGPUBuffer b,size_t o,size_t n)){return range(b,o,n);}
API(WGPUStatus,wgpuBufferReadMappedRange,(WGPUBuffer b,size_t o,void*d,size_t n)){void*p=range(b,o,n);if(!p)return WGPUStatus_Error;__builtin_memcpy(d,p,n);return WGPUStatus_Success;}API(WGPUStatus,wgpuBufferWriteMappedRange,(WGPUBuffer b,size_t o,void const*d,size_t n)){void*p=range(b,o,n);if(!p)return WGPUStatus_Error;__builtin_memcpy(p,d,n);return WGPUStatus_Success;}
API(void,wgpuBufferUnmap,(WGPUBuffer b)){Obj*o=(void*)b;if(!o->mapped)return;int wr=o->mapped==3||o->w;u32*p=cbeg(OP_unmap,5);p[0]=o->id;p[1]=wr;p[2]=o->moff;p[3]=o->mlen;p[4]=(u32)o->map;cend();if(wr)fin();put(o->map);o->map=0;o->mapped=0;o->w=0;o->moff=0;}
// ----- 列 (キュー) ----- 小さなデータは輪に写し、大きなデータは読み終わるまで待つ
static u32 data(u32*p,int i,const void*d,u32 n){if(n<=INL){p[i]=blob(d,n);p[i+1]=0;return 0;}p[i]=(u32)d;p[i+1]=1;return 1;}
API(void,wgpuQueueWriteBuffer,(WGPUQueue q,WGPUBuffer b,uint64_t off,void const*d,size_t n)){if(!n)return;u32*p=cbeg(OP_wbuf,5);p[0]=oid(b);p[1]=(u32)off;p[2]=n;u32 k=data(p,3,d,n);cend();if(k)fin();}
API(void,wgpuQueueWriteTexture,(WGPUQueue q,WGPUTexelCopyTextureInfo const*t,void const*d,size_t n,WGPUTexelCopyBufferLayout const*l,WGPUExtent3D const*z)){u32*p=cbeg(OP_wtex,6);p[0]=cps(t,S_TexelCopyTextureInfo);p[1]=cps(l,S_TexelCopyBufferLayout);p[2]=cps(z,S_Extent3D);p[3]=n;u32 k=data(p,4,d,n);cend();if(k)fin();}
API(WGPUFuture,wgpuQueueOnSubmittedWorkDone,(WGPUQueue q,WGPUQueueWorkDoneCallbackInfo c)){Fut*f=fut(F_WORK,c.mode,c.callback,c.userdata1,c.userdata2,0);u32*p=cbeg(OP_work,1);p[0]=(u32)f;cend();pub();return ret(f);}
// ----- 絵 -----
API(WGPUTexture,wgpuDeviceCreateTexture,(WGPUDevice d,WGPUTextureDescriptor const*s)){Obj*o=mk(K_Texture);o->use=s->usage;o->w=s->size.width;o->h=s->size.height;o->d=s->size.depthOrArrayLayers;o->mips=s->mipLevelCount;o->samples=s->sampleCount;o->fmt=s->format;o->dim=s->dimension?s->dimension:WGPUTextureDimension_2D;u32*p=cbeg(OP_mktex,3);p[0]=o->id;p[1]=oid(d);p[2]=cps(s,S_TextureDescriptor);cend();return(void*)o;}
API(WGPUTextureView,wgpuTextureCreateView,(WGPUTexture t,WGPUTextureViewDescriptor const*s)){Obj*o=mk(K_TextureView);u32*p=cbeg(OP_mkview,3);p[0]=o->id;p[1]=oid(t);p[2]=cps(s,S_TextureViewDescriptor);cend();return(void*)o;}
#define TG(n,r,f) API(r,wgpuTextureGet##n,(WGPUTexture t)){return(r)((Obj*)t)->f;}
TG(Width,uint32_t,w)TG(Height,uint32_t,h)TG(DepthOrArrayLayers,uint32_t,d)TG(MipLevelCount,uint32_t,mips)TG(SampleCount,uint32_t,samples)TG(Format,WGPUTextureFormat,fmt)TG(Dimension,WGPUTextureDimension,dim)TG(TextureBindingViewDimension,WGPUTextureViewDimension,vdim)TG(Usage,WGPUTextureUsage,use)
API(uint32_t,wgpuQuerySetGetCount,(WGPUQuerySet q)){return 0;}API(WGPUQueryType,wgpuQuerySetGetType,(WGPUQuerySet q)){return(WGPUQueryType)0;}API(void,wgpuExternalTextureSetLabel,(WGPUExternalTexture t,WGPUStringView s)){}
// ----- 窓に出す ----- 描く先は、いったん普通の絵。present のときに窓へ写す (途中で手を離しても、絵が消えないように)
API(WGPUSurface,wgpuInstanceCreateSurface,(WGPUInstance i,WGPUSurfaceDescriptor const*s)){const WGPUChainedStruct*c=s->nextInChain;while(c&&c->sType!=WGPUSType_SurfaceSourceNeo9)c=c->next;if(!c){say("wgpu: use WGPUSurfaceSourceNeo9 (webgpu/neo9.h)\n",48);return 0;}if(!start())return 0;Obj*o=mk(K_Surface);o->p=((WGPUSurfaceSourceNeo9*)c)->window;u32*p=cbeg(OP_surf,2);p[0]=o->id;p[1]=(u32)o->p;cend();if(F_GL(o->p,&H)<0){return 0;}return(void*)o;}
API(void,wgpuSurfaceSetLabel,(WGPUSurface s,WGPUStringView l)){}API(void,wgpuSurfaceConfigure,(WGPUSurface s,WGPUSurfaceConfiguration const*c)){Obj*o=(void*)s;o->w=c->width;o->h=c->height;o->fmt=c->format;o->use=c->usage;o->mips=c->presentMode;u32*p=cbeg(OP_surfcfg,3);p[0]=o->id;p[1]=oid(c->device);p[2]=cps(c,S_SurfaceConfiguration);cend();}API(void,wgpuSurfaceUnconfigure,(WGPUSurface s)){}
API(WGPUStatus,wgpuSurfaceGetCapabilities,(WGPUSurface s,WGPUAdapter a,WGPUSurfaceCapabilities*c)){static const WGPUTextureFormat f[2][2]={{WGPUTextureFormat_BGRA8Unorm,WGPUTextureFormat_RGBA8Unorm},{WGPUTextureFormat_RGBA8Unorm,WGPUTextureFormat_BGRA8Unorm}};static const WGPUPresentMode m[]={WGPUPresentMode_Fifo,WGPUPresentMode_Immediate};static const WGPUCompositeAlphaMode al[]={WGPUCompositeAlphaMode_Opaque};feat();c->usages=WGPUTextureUsage_RenderAttachment|WGPUTextureUsage_CopySrc|WGPUTextureUsage_CopyDst|WGPUTextureUsage_TextureBinding;c->formatCount=2;c->formats=f[names[3][255]&1];c->presentModeCount=2;c->presentModes=m;c->alphaModeCount=1;c->alphaModes=al;return WGPUStatus_Success;}API(void,wgpuSurfaceCapabilitiesFreeMembers,(WGPUSurfaceCapabilities c)){}
API(void,wgpuSurfaceGetCurrentTexture,(WGPUSurface s,WGPUSurfaceTexture*t)){Obj*o=(void*)s;chk();errs();N9Win_*v=o->p;if(v&&(v->w!=(int)o->w||v->h!=(int)o->h)){t->texture=0;t->status=WGPUSurfaceGetCurrentTextureStatus_Outdated;return;}Obj*x=mk(K_Texture);x->w=o->w;x->h=o->h;x->d=x->mips=x->samples=1;x->fmt=o->fmt;x->use=o->use;x->dim=WGPUTextureDimension_2D;u32*p=cbeg(OP_surfget,2);p[0]=x->id;p[1]=o->id;cend();t->texture=(void*)x;t->status=WGPUSurfaceGetCurrentTextureStatus_SuccessOptimal;}
API(WGPUStatus,wgpuSurfacePresent,(WGPUSurface s)){Obj*o=(void*)s;u32*p=cbeg(OP_present,2);p[0]=o->id;p[1]=o->mips!=WGPUPresentMode_Immediate&&o->mips!=WGPUPresentMode_Mailbox;cend();H.swaps++;pub();for(;;){int k=__atomic_load_n(&H.shown,__ATOMIC_SEQ_CST);if(H.swaps-k<2)break;waiton(&H.shown,k,50000000);chk();}F_ID();errs();return WGPUStatus_Success;}
// ----- 関数の一覧 -----
#define T_(r,n,a,c) r(*n)a;
typedef struct{WG_FUNCS(T_)}Api;static Api A;
#define NM_(r,n,a,c) #n "\0"
#define PT_(r,n,a,c) (WGPUProc)n,
static const char fnames[]=WG_FUNCS(NM_);static const WGPUProc procs[]={WG_FUNCS(PT_)};
API(WGPUProc,wgpuGetProcAddress,(WGPUStringView p)){const char*q=fnames;for(u32 i=0;i<sizeof procs/sizeof*procs;i++){u32 l=0;const char*z=p.data;u32 m=1;for(;q[l];l++)if(m&&(p.length!=WGPU_STRLEN&&l>=p.length||z[l]!=q[l]))m=0;if(m&&(p.length==WGPU_STRLEN?!z[l]:p.length==l))return procs[i];q+=l+1;}return 0;}
// ----- 返事を関数で受け取るものを、待って、値で返す形にしたもの。関数を渡せない言語 (Goose の extern、Ruby の Fiddle) が使う -----
static void n9_ad(WGPURequestAdapterStatus s,WGPUAdapter a,WGPUStringView m,void*u,void*v){*(WGPUAdapter*)u=a;}static void n9_dv(WGPURequestDeviceStatus s,WGPUDevice d,WGPUStringView m,void*u,void*v){*(WGPUDevice*)u=d;}static void n9_mp(WGPUMapAsyncStatus s,WGPUStringView m,void*u,void*v){*(int*)u=s==WGPUMapAsyncStatus_Success;}
EXPORT("neo9_adapter") WGPUAdapter neo9_adapter(WGPUInstance i){WGPUAdapter a=0;WGPURequestAdapterCallbackInfo c={0};c.mode=WGPUCallbackMode_AllowSpontaneous;c.callback=n9_ad;c.userdata1=&a;wgpuInstanceRequestAdapter(i,0,c);return a;}
EXPORT("neo9_device") WGPUDevice neo9_device(WGPUAdapter a){WGPUDevice d=0;WGPULimits l=WGPU_LIMITS_INIT;wgpuAdapterGetLimits(a,&l);WGPUDeviceDescriptor q={0};q.requiredLimits=&l;WGPURequestDeviceCallbackInfo c={0};c.mode=WGPUCallbackMode_AllowSpontaneous;c.callback=n9_dv;c.userdata1=&d;wgpuAdapterRequestDevice(a,&q,c);return d;}
EXPORT("neo9_window") WGPUSurface neo9_window(WGPUInstance i,void*win){WGPUSurfaceSourceNeo9 s={{0,WGPUSType_SurfaceSourceNeo9},win};WGPUSurfaceDescriptor d={&s.chain,{0,0}};return wgpuInstanceCreateSurface(i,&d);}
EXPORT("neo9_format") int neo9_format(WGPUSurface s,WGPUAdapter a){WGPUSurfaceCapabilities c=WGPU_SURFACE_CAPABILITIES_INIT;wgpuSurfaceGetCapabilities(s,a,&c);return c.formats[0];}
EXPORT("neo9_read") int neo9_read(WGPUInstance i,WGPUDevice d,WGPUBuffer b,u32 off,u32 n,void*out){WGPUBufferDescriptor q={0};q.size=n;q.usage=WGPUBufferUsage_MapRead|WGPUBufferUsage_CopyDst;WGPUBuffer t=wgpuDeviceCreateBuffer(d,&q);WGPUCommandEncoder e=wgpuDeviceCreateCommandEncoder(d,0);wgpuCommandEncoderCopyBufferToBuffer(e,b,off,t,0,n);WGPUCommandBuffer c=wgpuCommandEncoderFinish(e,0);wgpuQueueSubmit(wgpuDeviceGetQueue(d),1,&c);
int ok=0;WGPUBufferMapCallbackInfo k={0};k.mode=WGPUCallbackMode_WaitAnyOnly;k.callback=n9_mp;k.userdata1=&ok;WGPUFutureWaitInfo w={0};w.future=wgpuBufferMapAsync(t,WGPUMapMode_Read,0,n,k);wgpuInstanceWaitAny(i,1,&w,~0ull);if(ok)__builtin_memcpy(out,wgpuBufferGetConstMappedRange(t,0,n),n);wgpuBufferRelease(t);wgpuCommandBufferRelease(c);wgpuCommandEncoderRelease(e);return ok;}
EXPORT("api") const Api*api(void){
#define SET(r,n,a,c) A.n=n;
  WG_FUNCS(SET) return&A;}
