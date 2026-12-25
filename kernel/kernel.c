// neo9 のカーネル。全プロセス (Web Worker) が同じ共有メモリでこのコードを実行する。
// システムコールは関数呼び出しで、待つときだけ memory.atomic.wait で眠る。
// 名前と考え方は OS-9 に合わせてあるが、コードはすべて一から書いたもの。
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64; typedef int i32; typedef long long i64;
#define EX(n) __attribute__((export_name(#n)))
#define NPROC 64
#define NPATH 256
#define NPP 32          // 1 プロセスのパスの数
#define NMOD 256
#define NTERM 4
#define BSZ 4096
#define XBUF 65536
// ----- エラー番号 (OS-9 と同じ) -----
enum{E_PthFul=200,E_BPNum=201,E_BMode=203,E_BMID=205,E_MemFul=207,E_UnkSvc=208,E_EOF=211,E_FNA=214,E_BPNam=215,E_PNNF=216,E_CEF=218,E_MNF=221,E_IPrcID=224,E_NoChld=226,E_PrcAbt=228,E_PrcFul=229,E_BMCRC=232,E_Write=245,E_Full=248,E_BTyp=249,E_Signal=255};
enum{T_NONE,T_RBF,T_PIPE,T_TERM,T_NIL};
enum{A_R=1,A_W=2,A_E=4,A_PR=8,A_PW=16,A_PE=32,A_S=64,A_D=128};
extern u8 __heap_base[];
static inline void cpy(void*d,const void*s,u32 n){if(n)__builtin_memcpy(d,s,n);}
static inline void zero(void*d,u32 n){if(n)__builtin_memset(d,0,n);}
// ----- 鍵と眠り -----
static u32 klock;
static inline i32 cas(u32*p,u32 a,u32 b){return __sync_val_compare_and_swap(p,a,b)==a;}
static void lock();
// 画面側が Worker を止めても、すぐには止まらないことがある。止めた印のある Worker は、鍵を取れた所で永久に眠らせ、カーネルの中を触らせない
static u32 dead[64];static u32 self();
static void lock0(){u32 c=__sync_val_compare_and_swap(&klock,0,1);if(!c)return;do{if(c==2||__sync_val_compare_and_swap(&klock,1,2)!=0)__builtin_wasm_memory_atomic_wait32((int*)&klock,2,-1);}while((c=__sync_val_compare_and_swap(&klock,0,2))!=0);}
static void unlock(){if(__sync_fetch_and_sub(&klock,1)!=1){__atomic_store_n(&klock,0,__ATOMIC_SEQ_CST);__builtin_wasm_memory_atomic_notify((int*)&klock,1);}}
static void lock(){lock0();u32 i=self();if(i<64&&dead[i]){unlock();for(;;)__builtin_wasm_memory_atomic_wait32((int*)&dead[i],dead[i],-1);}}
// 画面側 (眠れない) 用
EX(m_lock) void m_lock(){while(!cas(&klock,0,2));}
EX(k_lockw) void k_lockw(){lock();}
EX(m_unlock) void m_unlock(){unlock();}
// ----- 表 -----
typedef struct{u32 type,ref,mode,obj;u64 pos;}Path;             // obj: RBF=FD の番号 PIPE/TERM=番号
typedef struct{u32 state,ppid,mod,fut,wait,sig,icpt,status,prio;u32 cwd,cxd;u32 xa,xl;u32 plen,mem;u32 lead;double t0,cpu;u32 sigt,worker,calls;u8 name[32];u16 path[NPP];u8 cwds[256],cxds[256];}Proc;
// lead: スレッドなら親のプロセスの番号、普通のプロセスなら 0。スレッドは番号と状態を自分で持ち、パスと作業ディレクトリは親のものを使う
_Static_assert(sizeof(Proc)==704&&__builtin_offsetof(Proc,name)==92,"Proc");
enum{P_FREE,P_QUEUE,P_RUN,P_ZOMB};
typedef struct{u32 used,ptr,size,link,type,attr,ed,crc,mem;u8 name[32];}Mod;
typedef struct{u32 used,buf,rd,wr,nr,nw,cap;}Pipe;
typedef struct{u32 ch,at;}Cell;
#define TW 256
#define TH 1024         // さかのぼれる行を含めた行数 (輪)
#define KQ 4096
typedef struct{u32 used,cells,cols,rows,x,y,fg,bg,fl,top,bot,base,lines,seq,curon,st,np,p[16],priv,sx,sy,u8n,u8c,krd,kwr,echo,lpid,nref,wrap,title,mouse;u8 kq[KQ],hist[32768];u32 hn,hp,fgm[2];}Term; // base=画面の一番上の行 (輪の番号)
static Proc procs[NPROC];static Path paths[NPATH];static Mod mods[NMOD];static Pipe pipes[64];static Term terms[NTERM];
static u8 xbuf[NPROC][XBUF] __attribute__((aligned(16)));static u8 kstack[NPROC+4][32768] __attribute__((aligned(16)));
static u32 self(){u32 a;__asm__("global.get __stack_pointer\nlocal.set %0":"=r"(a));return(a-1-(u32)kstack)>>15;}
static u32 L(u32 p){return procs[p].lead?procs[p].lead:p;}
static u32 dlp[NPROC];                                           // スレッドを使うプログラムの、つないだモジュールの帳面の場所 (プロセスのメモリーの中)
EX(k_dlp) u32 k_dlp(){return(u32)dlp;}
static u32 apf[NPROC];                                           // 追記で開いたパスの印
static u32 runseq,idle,want;static double now0;
static u32 heap0,heap1,disk0;                                    // ヒープの範囲、ディスクの始まり
EX(k_xbuf) u32 k_xbuf(u32 p){return(u32)xbuf[p];}EX(k_stack) u32 k_stack(u32 i){return(u32)kstack[i]+32768;}EX(k_procs) u32 k_procs(){return(u32)procs;}EX(k_psize) u32 k_psize(){return sizeof(Proc);}
EX(k_term) u32 k_term(u32 i){return(u32)&terms[i];}EX(k_want) u32 k_want(){return(u32)&want;}
// 眠る: wait に番地を書いておき、起こす側が自分の fut を動かす
static void wake(void*c){for(int i=1;i<NPROC;i++)if(procs[i].wait==(u32)c){procs[i].wait=0;__sync_fetch_and_add(&procs[i].fut,1);__builtin_wasm_memory_atomic_notify((int*)&procs[i].fut,1);}}
static i32 nap(u32 p,void*c,i64 ns){Proc*q=&procs[p];if(q->sig)return-1;u32 f=q->fut;q->wait=(u32)c;unlock();i32 r=__builtin_wasm_memory_atomic_wait32((int*)&q->fut,f,ns);lock();q->wait=0;return q->sig?-1:r==2?1:0;}
// ----- 文字 -----
static u32 len(const u8*s){u32 n=0;while(s[n])n++;return n;}
static u8 lc(u8 c){return c>='A'&&c<='Z'?c+32:c;}
static i32 eq(const u8*a,const u8*b){while(*a&&lc(*a)==lc(*b))a++,b++;return lc(*a)==lc(*b);}
static void scpy(u8*d,const u8*s,u32 n){u32 i=0;for(;i+1<n&&s[i];i++)d[i]=s[i];d[i]=0;}
// ----- ヒープ (モジュールとパイプ) ----- 先頭から探す簡単なもの
typedef struct Hb{u32 size,free;}Hb;
static u32 kalloc(u32 n){n=(n+15&~15)+16;for(u32 a=heap0;a<heap1;){Hb*b=(Hb*)a;while(b->free&&a+b->size<heap1&&((Hb*)(a+b->size))->free)b->size+=((Hb*)(a+b->size))->size;if(b->free&&b->size>=n){if(b->size>=n+64){Hb*c=(Hb*)(a+n);c->size=b->size-n;c->free=1;b->size=n;}b->free=0;return a+16;}a+=b->size;}return 0;}
static void kfree(u32 a){if(a)((Hb*)(a-16))->free=1;}
EX(k_heapfree) u32 k_heapfree(){u32 n=0;for(u32 a=heap0;a<heap1;a+=((Hb*)a)->size)if(((Hb*)a)->free)n+=((Hb*)a)->size;return n;}
// ===== RBF: ランダムブロックファイル ===== 4096 バイトのブロック。全体がメモリにあり、変わった所だけを保存係が書き出す
typedef struct{u8 magic[8];u32 blocks,bsz,root,map,mapn,free,ver,hint;u8 name[32];double made;}Ident;
typedef struct{u32 attr,links,nseg,owner;u64 size;double mtime,ctime;u8 rsv[64-40];struct{u32 lsn,n;}seg[500];}Fd;
typedef struct{u8 name[56];u32 fd,rsv;}De;
static u32 dirty[8192],dseq;                                      // 262144 ブロック = 1GB 分
#define ID ((Ident*)disk0)
static inline u8*blk(u32 n){return(u8*)(disk0+n*BSZ);}
static void mark(u32 b){__sync_fetch_and_or(&dirty[b>>5],1u<<(b&31));}
static i32 need(u32 b){u32 e=(disk0>>16)+((b+1)*BSZ+65535>>16);u32 s=__builtin_wasm_memory_size(0);return e<=s||__builtin_wasm_memory_grow(0,e-s)!=(unsigned long)-1;}
EX(k_dirty) u32 k_dirty(){return(u32)dirty;}EX(k_disk) u32 k_disk(){return disk0;}EX(k_dseq) u32 k_dseq(){return(u32)&dseq;}
static i32 used(u32 b){return blk(ID->map)[b>>3]>>(b&7)&1;}
static void setb(u32 b,i32 on){u8*m=blk(ID->map)+(b>>3);if(on)*m|=1<<(b&7);else*m&=~(1<<(b&7));mark(ID->map+(b>>15));ID->free+=on?-1:1;mark(0);}
// n 個までの続いた空きを取る → 個数。at の続きを先に試す
// n ブロックが続いて空いている所を探す。なければ、いちばん長く空いている所。*f0 は最初に見つけた空き
// (近い空きから順に取ると、細かく分かれたディスクでは、空きが十分でも区切りが 500 個を超えて書けなくなる)
static u32 brun(u32 n,u32*f0){u32 N=ID->blocks,h=ID->hint,bb=0,bm=0,b=0,m=0;*f0=0;if(!h||h>=N)h=1;u32*w=(u32*)blk(ID->map);for(int t=0;t<2;t++){u32 c=t?1:h,e=t?h:N;m=0;while(c<e){if(!(c&31)&&c+32<=e&&w[c>>5]==0xffffffffu){m=0;c+=32;continue;}if(used(c)){m=0;c++;continue;}if(!m){b=c;if(!*f0)*f0=c;}if(!(c&31)&&c+32<=e&&!w[c>>5]){m+=32;c+=32;}else{m++;c++;}if(m>bm){bm=m;bb=b;if(m>=n)return b;}}}return bb;}
static u32 balloc(u32 at,u32 n,u32*got){u32 N=ID->blocks,b,f0;if(at&&at<N&&!used(at))b=f0=at;else{b=brun(n,&f0);if(!b)return 0;}u32 m;for(;;b=f0){m=0;while(m<n&&b+m<N&&!used(b+m))m++;if(need(b+m-1))break;if(b==f0)return 0;}for(u32 i=0;i<m;i++)setb(b+i,1);if(b==f0)ID->hint=b+m<N?b+m:1;*got=b;return m;}
static Fd*fdp(u32 f){return(Fd*)blk(f);}
static u32 fcap(Fd*f){u32 n=0;for(u32 i=0;i<f->nseg;i++)n+=f->seg[i].n;return n;}
static u32 bmap(Fd*f,u32 b,u32*run){for(u32 i=0;i<f->nseg;i++){if(b<f->seg[i].n){*run=f->seg[i].n-b;return f->seg[i].lsn+b;}b-=f->seg[i].n;}return 0;}
static i32 fgrow(u32 fd,u32 want){Fd*f=fdp(fd);u32 c=fcap(f);while(c<want){u32 g,at=f->nseg?f->seg[f->nseg-1].lsn+f->seg[f->nseg-1].n:0,ask=want-c;if(ask<(c>>2))ask=c>>2;if(ask>4096&&want-c<4096)ask=4096;u32 m=balloc(at,ask,&g);if(!m)return E_Full;if(at==g&&f->nseg)f->seg[f->nseg-1].n+=m;else{if(f->nseg>=500){for(u32 i=0;i<m;i++)setb(g+i,0);return E_Full;}f->seg[f->nseg].lsn=g;f->seg[f->nseg++].n=m;}c+=m;}mark(fd);return 0;}
static void ftrim(u32 fd,u32 keep){Fd*f=fdp(fd);u32 c=0,i=0;for(;i<f->nseg;i++){u32 n=f->seg[i].n;if(c+n>keep){u32 k=keep>c?keep-c:0;for(u32 j=k;j<n;j++)setb(f->seg[i].lsn+j,0);f->seg[i].n=k;c+=k;}else c+=n;}u32 j=0;for(i=0;i<f->nseg;i++)if(f->seg[i].n)f->seg[j++]=f->seg[i];f->nseg=j;mark(fd);}
// ディレクトリ
static De*dent(Fd*d,u32 i){u32 r,b=bmap(d,i/64,&r);return(De*)blk(b)+i%64;}
static u32 dfind(u32 dir,const u8*n,u32*ix){Fd*d=fdp(dir);u32 c=d->size/64;for(u32 i=0;i<c;i++){De*e=dent(d,i);if(e->fd&&eq(e->name,n)){if(ix)*ix=i;return e->fd;}}return 0;}
static i32 dadd(u32 dir,const u8*n,u32 fd){Fd*d=fdp(dir);u32 c=d->size/64,i=0;for(;i<c;i++)if(!dent(d,i)->fd)break;if(i==c){i32 e=fgrow(dir,c/64+1);if(e)return e;d->size+=64;}De*e=dent(d,i);zero(e,64);scpy(e->name,n,56);e->fd=fd;u32 r;mark(bmap(d,i/64,&r));d->mtime=now0;mark(dir);return 0;}
static u32 newfd(u32 attr){u32 g;if(!balloc(0,1,&g))return 0;zero(blk(g),BSZ);Fd*f=fdp(g);f->attr=attr;f->links=1;f->mtime=f->ctime=now0;mark(g);return g;}
static i32 mkdirat(u32 dir,const u8*n){if(dfind(dir,n,0))return E_CEF;u32 f=newfd(A_D|0x3f);if(!f)return E_Full;i32 e;if((e=dadd(f,(u8*)"..",dir))||(e=dadd(f,(u8*)".",f))||(e=dadd(dir,n,f)))return e;return 0;}
// パス名をたどる。last に最後の名前、返り値はその親 (なければ 0)
static struct{const char*n;u32 t,o;}devs[]={{"h0",T_RBF,0},{"dd",T_RBF,0},{"term",T_TERM,0},{"w",T_TERM,9},{"w1",T_TERM,1},{"w2",T_TERM,2},{"w3",T_TERM,3},{"pipe",T_PIPE,0},{"nil",T_NIL,0}};
static i32 walk(u32 cwd,const u8*s,u32*par,u8*last,u32*dt,u32*dobj){u32 d=cwd;*dt=T_RBF;last[0]=0;while(*s==' ')s++;if(*s=='/'){u8 n[64];u32 i=0;s++;while(*s&&*s!='/'&&i<63)n[i++]=*s++;n[i]=0;u32 k=0;for(;k<sizeof devs/sizeof*devs;k++)if(eq((u8*)devs[k].n,n))break;if(k==sizeof devs/sizeof*devs)return E_MNF;*dt=devs[k].t;*dobj=devs[k].o;if(*dt!=T_RBF)return 0;d=ID->root;}
if(!d)return E_PNNF;for(;;){while(*s=='/')s++;if(!*s)break;u8 n[56];u32 i=0;while(*s&&*s!='/'){if(i<55)n[i++]=*s;s++;}n[i]=0;while(i&&n[i-1]==' ')n[--i]=0;if(last[0]){u32 f=dfind(d,last,0);if(!f)return E_PNNF;if(!(fdp(f)->attr&A_D))return E_PNNF;d=f;}if(n[0]=='.'&&n[1]=='.'&&n[2]=='.'){/* ... は 2 つ上 (OS-9 と同じ) */u32 up=i-1;while(up-->1){u32 f=dfind(d,(u8*)"..",0);d=f?f:d;}n[2]=0;}cpy(last,n,56);}*par=d;return 0;}
static u32 resolve(u32 cwd,const u8*s,i32*err){u32 par,dt,o;u8 l[56];i32 e=walk(cwd,s,&par,l,&dt,&o);if(e){*err=e;return 0;}if(dt!=T_RBF){*err=E_BPNam;return 0;}if(!l[0])return par;u32 f=dfind(par,l,0);if(!f)*err=E_PNNF;return f;}
static void unref(u32 fd){Fd*f=fdp(fd);if(--f->links==0){for(int i=0;i<NPATH;i++)if(paths[i].ref&&paths[i].type==T_RBF&&paths[i].obj==fd){f->links=0;mark(fd);return;}ftrim(fd,0);setb(fd,0);}mark(fd);}
// ===== モジュール =====
static u32 crcs(u32 c,const u8*p,u32 n){static u32 T[256];if(!T[255])for(u32 i=0;i<256;i++){u32 c=i;for(int k=0;k<8;k++)c=c&1?0xedb88320^c>>1:c>>1;T[i]=c;}while(n--)c=T[(c^*p++)&255]^c>>8;return c;}
static u32 crc32(const u8*p,u32 n){return~crcs(~0u,p,n);}
// 形: wasm の見出し 8 バイト、独自の区画 "neo9" {87CD 型 属性/改訂 版 名前[32] 大きさ メモリ CRC}
typedef struct __attribute__((packed)){u16 sync;u8 type,attr,ed,rsv;u8 name[32];u32 size,mem,crc;}Mh;
#define MHO 15
static i32 mcheck(const u8*b,u32 n,Mh*h){if(n<MHO+sizeof(Mh)||b[0]||b[1]!='a'||b[2]!='s'||b[3]!='m'||b[8]!=0||b[10]!=4||b[11]!='n'||b[12]!='e'||b[13]!='o'||b[14]!='9')return E_BMID;cpy(h,b+MHO,sizeof(Mh));if(h->sync!=0xcd87||h->size>n)return E_BMID;return crc32(b+MHO+sizeof(Mh),h->size-MHO-sizeof(Mh))==h->crc?0:E_BMCRC;}
static i32 mfind(const u8*n){const u8*b=n;for(const u8*s=n;*s;s++)if(*s=='/')b=s+1;for(int i=0;i<NMOD;i++)if(mods[i].used&&eq(mods[i].name,b))return i;return-1;}
static i32 mkill(u32 i){if(mods[i].link)return 0;kfree(mods[i].ptr);mods[i].used=0;return 1;}
// ファイルから読み込む。並んでいるモジュールをすべて登録し、最初の番号を返す
static i32 mload(u32 fd){Fd*f=fdp(fd);u32 n=f->size,first=NMOD;if(f->attr&A_D)return-E_FNA;if(!n)return-E_BMID;u32 tmp=kalloc(n);if(!tmp)return-E_MemFul;for(u32 o=0;o<n;){u32 r,b=bmap(f,o/BSZ,&r),m=r*BSZ;if(m>n-o)m=n-o;cpy((u8*)tmp+o,blk(b),m);o+=m;}
i32 e=0;for(u32 o=0;o<n;){Mh h;if((e=mcheck((u8*)tmp+o,n-o,&h)))break;i32 k=mfind(h.name);if(k>=0){Mod*m=&mods[k];if(first==NMOD)first=k;if((h.attr&15)>=(m->attr&15)&&!m->link&&h.crc!=m->crc)mkill(k);else{o+=h.size;continue;}}for(k=0;k<NMOD&&mods[k].used;k++);if(k==NMOD){e=E_MemFul;break;}Mod*m=&mods[k];u32 q=kalloc(h.size);if(!q){e=E_MemFul;break;}cpy((u8*)q,(u8*)tmp+o,h.size);m->used=1;m->ptr=q;m->size=h.size;m->link=0;m->type=h.type;m->attr=h.attr;m->ed=h.ed;m->crc=h.crc;m->mem=h.mem;scpy(m->name,h.name,32);if(first==NMOD||!mods[first].used)first=k;o+=h.size;}
kfree(tmp);return first==NMOD?-(e?e:E_BMID):(i32)first;}
// ===== 端末 =====
static u16 pal16[16]={0x0861,0xda69,0x3df0,0xe5c9,0x3c9c,0xb33a,0x45d9,0xce79,0x632d,0xfb8d,0x67f3,0xff2d,0x6e1f,0xdcbf,0x6f7f,0xffff};
static u16 rgb565(u32 r,u32 g,u32 b){return(r>>3)<<11|(g>>2)<<5|b>>3;}
static u16 pal256(u32 n){if(n<16)return pal16[n];if(n>=232){u32 v=8+(n-232)*10;return rgb565(v,v,v);}n-=16;u32 r=n/36,g=n/6%6,b=n%6;
#define L6(x) ((x)?55+(x)*40:0)
return rgb565(L6(r),L6(g),L6(b));}
#define DFG 0xbdf7
#define DBG 0x0000      // 0 は「背景の色」
static Cell*row(Term*t,u32 y){return(Cell*)t->cells+((t->base+y)%TH)*TW;}
static void tblank(Term*t,u32 y,u32 a,u32 b){Cell*c=row(t,y);for(;a<b;a++){c[a].ch=32;c[a].at=DFG|t->bg<<16;}}
static void tinit(Term*t){t->x=t->y=0;t->fg=DFG;t->bg=DBG;t->fl=0;t->top=0;t->bot=t->rows-1;t->st=0;t->curon=1;t->wrap=0;for(u32 y=0;y<t->rows;y++)tblank(t,y,0,TW);}
static i32 topen(u32 i){Term*t=&terms[i];if(t->used)return 0;u32 c=kalloc(TW*TH*sizeof(Cell));if(!c)return E_MemFul;t->cells=c;t->used=1;if(!t->cols){t->cols=80;t->rows=25;}t->echo=1;t->base=t->lines=0;tinit(t);return 0;}
static void tscroll(Term*t){if(!t->top&&t->bot==t->rows-1){t->base=(t->base+1)%TH;if(t->lines<TH-t->rows)t->lines++;tblank(t,t->rows-1,0,TW);return;}for(u32 y=t->top;y<t->bot;y++)cpy(row(t,y),row(t,y+1),TW*sizeof(Cell));tblank(t,t->bot,0,TW);}
static void tdown(Term*t,u32 a){for(u32 y=t->bot;y>a;y--)cpy(row(t,y),row(t,y-1),TW*sizeof(Cell));tblank(t,a,0,TW);}
static void tup(Term*t,u32 a){for(u32 y=a;y<t->bot;y++)cpy(row(t,y),row(t,y+1),TW*sizeof(Cell));tblank(t,t->bot,0,TW);}
static void tlf(Term*t){if(t->y==t->bot)tscroll(t);else if(t->y<t->rows-1)t->y++;}
static i32 wide(u32 c){return c>=0x1100&&(c<0x1160||c>=0x2e80&&c<0xa4d0&&c!=0x303f||c>=0xac00&&c<0xd7a4||c>=0xf900&&c<0xfb00||c>=0xfe30&&c<0xfe70||c>=0xff00&&c<0xff61||c>=0xffe0&&c<0xffe7||c>=0x1f300&&c<0x1f650||c>=0x1f680&&c<0x1f700||c>=0x1f900&&c<0x1fa00||c>=0x20000&&c<0x3fffe);}
static void tput(Term*t,u32 c){i32 w=wide(c)?2:1;if(t->wrap||t->x+w>t->cols){if(!t->wrap&&t->x<t->cols)row(t,t->y)[t->x].ch=0xfffe;t->x=0;t->wrap=0;tlf(t);}Cell*r=row(t,t->y);if(t->x&&r[t->x].ch==0xffff)r[t->x-1].ch=32;r[t->x].ch=c|t->fl<<21;r[t->x].at=t->fg|t->bg<<16;if(w==2){r[t->x+1].ch=0xffff;r[t->x+1].at=r[t->x].at;}else if(t->x+1<t->cols&&r[t->x+1].ch==0xffff)r[t->x+1].ch=32;t->x+=w;if(t->x>=t->cols){t->x=t->cols-1;t->wrap=1;}}
static void sgr(Term*t){for(u32 i=0;i<=t->np;i++){u32 v=t->p[i];if(!v){t->fg=DFG;t->bg=DBG;t->fl=0;}else if(v==1)t->fl|=1;else if(v==2)t->fl|=8;else if(v==3)t->fl|=16;else if(v==4)t->fl|=2;else if(v==7)t->fl|=4;else if(v==22)t->fl&=~9;else if(v==23)t->fl&=~16;else if(v==24)t->fl&=~2;else if(v==27)t->fl&=~4;else if(v>=30&&v<38)t->fg=pal16[v-30];else if(v==39)t->fg=DFG;else if(v>=40&&v<48)t->bg=pal16[v-40];else if(v==49)t->bg=DBG;else if(v>=90&&v<98)t->fg=pal16[v-82];else if(v>=100&&v<108)t->bg=pal16[v-92];else if((v==38||v==48)&&i+2<=t->np){u32 c;if(t->p[i+1]==5){c=pal256(t->p[i+2]);i+=2;}else{c=rgb565(t->p[i+2],t->p[i+3],t->p[i+4]);i+=4;}if(!c)c=0x0020;if(v==38)t->fg=c;else t->bg=c;}}}
static void csi(Term*t,u8 c){u32 a=t->p[0],n=a?a:1,b=t->p[1];t->wrap=t->wrap&&c=='m';switch(c){case'A':t->y=t->y>n?t->y-n:0;break;case'B':t->y=t->y+n<t->rows?t->y+n:t->rows-1;break;case'C':t->x=t->x+n<t->cols?t->x+n:t->cols-1;break;case'D':t->x=t->x>n?t->x-n:0;break;case'G':t->x=n<=t->cols?n-1:t->cols-1;break;case'd':t->y=n<=t->rows?n-1:t->rows-1;break;
case'H':case'f':t->y=(n<=t->rows?n:t->rows)-1;b=b?b:1;t->x=(b<=t->cols?b:t->cols)-1;break;case'J':if(a==2||a==3){for(u32 y=0;y<t->rows;y++)tblank(t,y,0,TW);if(a==3)t->lines=0;}else if(a==1){for(u32 y=0;y<t->y;y++)tblank(t,y,0,TW);tblank(t,t->y,0,t->x+1);}else{tblank(t,t->y,t->x,TW);for(u32 y=t->y+1;y<t->rows;y++)tblank(t,y,0,TW);}break;case'K':tblank(t,t->y,a?0:t->x,a==1?t->x+1:TW);break;
case'L':while(n--)tdown(t,t->y);break;case'M':while(n--)tup(t,t->y);break;case'P':case'@':{Cell*r=row(t,t->y);if(n>t->cols-t->x)n=t->cols-t->x;if(c=='P'){for(u32 i=t->x;i+n<t->cols;i++)r[i]=r[i+n];tblank(t,t->y,t->cols-n,t->cols);}else{for(u32 i=t->cols-1;i>=t->x+n;i--)r[i]=r[i-n];tblank(t,t->y,t->x,t->x+n);}break;}
case'm':sgr(t);break;case'r':t->top=a?a-1:0;t->bot=(b&&b<=t->rows?b:t->rows)-1;if(t->bot<=t->top){t->top=0;t->bot=t->rows-1;}t->x=t->y=0;break;case's':t->sx=t->x;t->sy=t->y;break;case'u':t->x=t->sx;t->y=t->sy;break;case'h':case'l':if(t->priv&&a==25)t->curon=c=='h';if(t->priv&&a>=1000&&a<=1006)t->mouse=c=='h';break;}}
static void tkey(Term*t,u8 c){u32 n=(t->kwr+1)%KQ;if(n==t->krd)return;t->kq[t->kwr]=c;t->kwr=n;}
static void tout(Term*t,const u8*s,u32 n){while(n--){u8 c=*s++;if(t->st==1){t->st=0;if(c=='['){t->st=2;t->np=0;t->priv=0;zero(t->p,64);}else if(c==']')t->st=3;else if(c=='7'){t->sx=t->x;t->sy=t->y;}else if(c=='8'){t->x=t->sx;t->y=t->sy;}else if(c=='M'){if(t->y==t->top)tdown(t,t->top);else if(t->y)t->y--;}else if(c=='c')tinit(t);continue;}
if(t->st==2){if(c>='0'&&c<='9')t->p[t->np]=t->p[t->np]*10+c-48;else if(c==';'){if(t->np<15)t->np++;}else if(c=='?')t->priv=1;else if(c>=0x40){t->st=0;if(c=='n'&&t->p[0]==6){u8 b[24];u32 k=0,v=t->y+1;b[k++]=27;b[k++]='[';if(v>99)b[k++]=48+v/100;if(v>9)b[k++]=48+v/10%10;b[k++]=48+v%10;b[k++]=';';v=t->x+1;if(v>99)b[k++]=48+v/100;if(v>9)b[k++]=48+v/10%10;b[k++]=48+v%10;b[k++]='R';for(u32 i=0;i<k;i++)tkey(t,b[i]);}else csi(t,c);}continue;}
if(t->st==3){if(c==7||c==27)t->st=0;continue;}
if(c<32){if(t->u8n)t->u8n=0;switch(c){case 7:t->title++;break;case 8:if(t->x)t->x--;t->wrap=0;break;case 9:t->x=(t->x|7)+1;if(t->x>=t->cols)t->x=t->cols-1;break;case 10:t->x=0;t->wrap=0;tlf(t);break;case 12:for(u32 y=0;y<t->rows;y++)tblank(t,y,0,TW);t->x=t->y=0;t->wrap=0;break;case 13:t->x=0;t->wrap=0;break;case 27:t->st=1;break;}continue;}
if(c<128){t->u8n=0;tput(t,c);continue;}if(t->u8n&&(c&0xc0)==0x80){t->u8c=t->u8c<<6|c&63;if(!--t->u8n)tput(t,t->u8c);}else if((c&0xe0)==0xc0){t->u8n=1;t->u8c=c&31;}else if((c&0xf0)==0xe0){t->u8n=2;t->u8c=c&15;}else if((c&0xf8)==0xf0){t->u8n=3;t->u8c=c&7;}else{t->u8n=0;tput(t,0xfffd);}}
__atomic_fetch_add(&t->seq,1,__ATOMIC_RELAXED);}
static i32 tget(u32 p,Term*t){while(t->krd==t->kwr)if(nap(p,&t->krd,-1)<0)return-1;u8 c=t->kq[t->krd];t->krd=(t->krd+1)%KQ;return c;}
// 1 文字戻る (行をまたぐ)
static void tback(Term*t){for(;;){if(t->wrap)t->wrap=0;else if(t->x)t->x--;else if(t->y){t->y--;t->x=t->cols-1;}else return;u32 c=row(t,t->y)[t->x].ch;if(c!=0xffff&&c!=0xfffe)return;}}
static u32 chars(const u8*s,u32 n){u32 k=0;while(n--)k+=(*s++&0xc0)!=0x80;return k;}
// b の at から後ろを書き直し、カーソルを at へ戻す。cl は消えた幅
static void tredo(Term*t,u8*b,u32 at,u32 n,u32 cl){if(!t->echo)return;tout(t,b+at,n-at);for(u32 i=0;i<cl;i++)tput(t,32);u32 k=chars(b+at,n-at)+cl;while(k--)tback(t);t->seq++;}
static u32 complete(u32 p,u8*b,u32 cur,u8*add);
// ----- 前に打った行 ----- hist に「長さ 2 バイト、中身」を古い順に並べる
static u32 hlen(Term*t,u32 o){return t->hist[o]|t->hist[o+1]<<8;}
static u32 hat(Term*t,u32 i){u32 o=0;while(i--)o+=hlen(t,o)+2;return o;}
static void hadd(Term*t,const u8*b,u32 n){if(!n||n>=1000)return;if(t->hn){u32 o=hat(t,t->hn-1);if(hlen(t,o)==n){u32 i=0;while(i<n&&t->hist[o+2+i]==b[i])i++;if(i==n)return;}}
while(t->hn&&(t->hp+n+2>sizeof t->hist||t->hn>=500)){u32 l=hlen(t,0)+2;for(u32 i=l;i<t->hp;i++)t->hist[i-l]=t->hist[i];t->hp-=l;t->hn--;}t->hist[t->hp]=n;t->hist[t->hp+1]=n>>8;cpy(t->hist+t->hp+2,b,n);t->hp+=n+2;t->hn++;}
// b で始まる、いちばん新しい行 → その続き。なければ 0
static u8*hpre(Term*t,const u8*b,u32 n,u32*l){u8*g=0;for(u32 i=0,o=0;i<t->hn;i++){u32 m=hlen(t,o);if(m>n){u32 k=0;while(k<n&&t->hist[o+2+k]==b[k])k++;if(k==n){g=t->hist+o+2+n;*l=m-n;}}o+=m+2;}return g;}
// 文字 q を含む行を、e 番目より前から探す (大小は区別しない) → 番号。なければ -1
static i32 hfind(Term*t,i32 e,const u8*q,u32 n){i32 r=-1;for(i32 i=0,o=0;i<e;i++){u32 m=hlen(t,o);for(u32 a=0;a+n<=m&&n;a++){u32 k=0;while(k<n&&lc(t->hist[o+2+a+k])==lc(q[k]))k++;if(k==n){r=i;break;}}o+=m+2;}return r;}
// 今の行の残りにおさまる分だけ、色をつけて書く (はみ出さないので、tblank だけで消せる)
static void tshow(Term*t,const u8*s,u32 n,u32 fg){u32 f=t->fg,l=t->fl;t->fg=fg;t->fl=0;for(u32 i=0;i<n;){u32 k=s[i]>=0xf0?4:s[i]>=0xe0?3:s[i]>=0xc0?2:1;if(t->wrap||t->x+(k>2?2:1)>=t->cols||i+k>n)break;tout(t,s+i,k);i+=k;}t->fg=f;t->fl=l;}
// Ctrl+R: 前の行を探す → 選んだ行の番号。やめたら -1、止められたら -2。*run は Enter で決めたとき 1
static i32 tfind(u32 p,Term*t,i32*run){u8 q[64];u32 n=0,x0=t->x;i32 sel=-1;*run=0;for(;;){tshow(t,(u8*)"探す: ",8,DFG);tshow(t,q,n,pal16[11]);u32 x=t->x;tshow(t,(u8*)"  ",2,DFG);if(sel>=0){u32 o=hat(t,sel);tshow(t,t->hist+o+2,hlen(t,o),DFG);}else if(n)tshow(t,(u8*)"見つかりません",21,pal16[8]);else tshow(t,(u8*)"前に打った行の一部を打ってください",51,pal16[8]);t->x=x;t->wrap=0;t->seq++;
i32 c=tget(p,t);t->x=x0;tblank(t,t->y,x0,TW);t->seq++;if(c<0)return-2;if(c==13||c==10){*run=sel>=0;return sel;}if(c==27){if(t->krd!=t->kwr&&t->kq[t->krd]=='['){tget(p,t);while((c=tget(p,t))>=0&&c<0x40);}return sel;}if(c==9)return sel;if(c==7||c==24)return-1;
if(c==18){if(sel>=0){i32 k=hfind(t,sel,q,n);if(k>=0)sel=k;}continue;}if(c==8||c==127){if(n){do n--;while(n&&(q[n]&0xc0)==0x80);}sel=hfind(t,t->hn,q,n);continue;}if(c<32)continue;u8 u[4];u32 k=0;u[k++]=c;for(u32 m=c>=0xf0?3:c>=0xe0?2:c>=0xc0?1:0;m--;)u[k++]=tget(p,t);if(n+k<=sizeof q){cpy(q+n,u,k);n+=k;}sel=hfind(t,t->hn,q,n);}}
// 1 行の編集。←→ で移動、↑↓ で前の行、Tab で名前の補完、Ctrl+X で消す、行の始めの Esc は終わり
// echo が 2 (シェルの入力) なら、前の行から続きの候補を薄く出し (→ か End で決まる)、Ctrl+R で前の行を探せる
static i32 tline(u32 p,Term*t,u8*b,u32 max){u32 n=0,cur=0,h=t->hn;
#define LEFT() do{do cur--;while(cur&&(b[cur]&0xc0)==0x80);if(t->echo)tback(t);}while(0)
#define DELC() do{u32 e=cur+1;while(e<n&&(b[e]&0xc0)==0x80)e++;for(u32 i=e;i<n;i++)b[cur+i-e]=b[i];n-=e-cur;tredo(t,b,cur,n,2);}while(0)
#define CLR() do{while(cur)LEFT();u32 w=chars(b,n)*2;n=0;tredo(t,b,0,0,w);}while(0)
#define MORE() do{u32 l;u8*g=t->echo==2&&n?hpre(t,b,n,&l):0;if(g&&n+l<max){cpy(b+n,g,l);tout(t,g,l);cur=n+=l;}}while(0)
for(;;){u32 gl=0;u8*g=t->echo==2&&n&&cur==n&&!t->wrap&&t->krd==t->kwr?hpre(t,b,n,&gl):0;if(g){u32 x=t->x;tshow(t,g,gl,pal16[8]);t->x=x;t->wrap=0;t->seq++;}i32 c=tget(p,t);if(g){tblank(t,t->y,t->x,TW);t->seq++;}if(c<0)return-E_Signal;
if(c==18&&t->echo==2){CLR();i32 run,k=tfind(p,t,&run);if(k==-2)return-E_Signal;h=t->hn;if(k<0)continue;u32 o=hat(t,k),l=hlen(t,o);if(l>max-1)l=max-1;cpy(b,t->hist+o+2,l);cur=n=l;tout(t,b,n);if(!run)continue;c=13;}
if(c==27){if(t->krd!=t->kwr&&t->kq[t->krd]=='['){tget(p,t);c=tget(p,t);
if(c=='A'||c=='B'){u32 q=h;if(c=='A'){if(!h)continue;q=h-1;}else if(h<t->hn)q=h+1;else continue;u32 o=hat(t,q),l;u8*H=t->hist;h=q;CLR();if(q<t->hn){l=hlen(t,o);if(l>max-1)l=max-1;cpy(b,H+o+2,l);cur=n=l;if(t->echo)tout(t,b,n);}}
else if(c=='D'){if(cur)LEFT();t->seq++;}else if(c=='C'){if(cur<n){u32 a=cur++;while(cur<n&&(b[cur]&0xc0)==0x80)cur++;if(t->echo)tout(t,b+a,cur-a);}else MORE();}else if(c=='H'){while(cur)LEFT();t->seq++;}else if(c=='F'){if(cur==n)MORE();else{if(t->echo)tout(t,b+cur,n-cur);cur=n;}}else{i32 k=c;while(c<0x40&&c>=0)c=tget(p,t);if(k=='3'&&cur<n)DELC();}continue;}if(!n)return-E_EOF;continue;}
if(c==13||c==10){if(t->echo){tout(t,b+cur,n-cur);tout(t,(u8*)"\n",1);}b[n++]=10;if(t->echo)hadd(t,b,n-1);return n;}
if(c==8||c==127){if(cur){LEFT();DELC();}}else if(c==24||c==21)CLR();else if(c==1){while(cur)LEFT();t->seq++;}else if(c==4){if(!n)return-E_EOF;}
else if(c>=32||c==9){u8 q[64];u32 k=0;if(c==9){k=complete(p,b,cur,q);if(!k)continue;}else{q[k++]=c;for(u32 m=c>=0xf0?3:c>=0xe0?2:c>=0xc0?1:0;m--;)q[k++]=tget(p,t);}if(n+k<max){for(u32 i=n;i-->cur;)b[i+k]=b[i];cpy(b+cur,q,k);n+=k;if(t->echo)tout(t,q,k);cur+=k;if(cur<n)tredo(t,b,cur,n,0);}}}}
// ===== プロセス =====
static u32 complete(u32 p,u8*b,u32 cur,u8*add){u32 s=cur;while(s&&!(b[s-1]==' '||b[s-1]=='<'||b[s-1]=='>'||b[s-1]=='!'||b[s-1]=='|'||b[s-1]=='&'||b[s-1]==';'||b[s-1]=='('||b[s-1]=='='))s--;u32 k=s;while(k&&b[k-1]==' ')k--;i32 cmd=!k||b[k-1]=='!'||b[k-1]=='|'||b[k-1]=='&'||b[k-1]==';'||b[k-1]=='(',tries=cmd?2:1;u32 sl=cur;while(sl>s&&b[sl-1]!='/')sl--;u8 d[256],pre[56];u32 dn=sl-s;if(dn>250||cur-sl>54)return 0;cpy(d,b+s,dn);d[dn]=0;cpy(pre,b+sl,cur-sl);u32 pn=cur-sl;
for(int g=0;g<tries;g++){u32 base=cmd&&!g?procs[p].cxd:procs[p].cwd;i32 e=0;u32 f=dn?resolve(base,d,&e):base;if(e||!f||!(fdp(f)->attr&A_D))continue;u8 best[56];u32 bl=0,hits=0,dir=0;u32 c=fdp(f)->size/64;for(u32 i=0;i<c;i++){De*x=dent(fdp(f),i);if(!x->fd||x->name[0]=='.')continue;u32 j=0;while(j<pn&&x->name[j]&&lc(x->name[j])==lc(pre[j]))j++;if(j<pn)continue;if(!hits++){cpy(best,x->name,56);bl=len(best);dir=fdp(x->fd)->attr&A_D;}else{u32 q=0;while(q<bl&&lc(best[q])==lc(x->name[q]))q++;bl=q;}}if(!hits)continue;u32 n=0;for(u32 i=pn;i<bl;i++)add[n++]=best[i];if(hits==1)add[n++]=dir?'/':' ';return n;}return 0;}
static i32 newpath(u32 p,u32*ix){Proc*q=&procs[L(p)];u32 i=0;for(;i<NPP&&q->path[i];i++);if(i==NPP)return E_PthFul;u32 k=1;for(;k<NPATH&&paths[k].ref;k++);if(k==NPATH)return E_PthFul;zero(&paths[k],sizeof(Path));paths[k].ref=1;q->path[i]=k;*ix=i;return 0;}
static Path*gp(u32 p,u32 n){p=L(p);if(n>=NPP||!procs[p].path[n])return 0;return&paths[procs[p].path[n]];}
static void pclose(u32 k){Path*q=&paths[k];if(--q->ref)return;if(q->type==T_PIPE){Pipe*z=&pipes[q->obj];if(q->mode&1)z->nr--;if(q->mode&2)z->nw--;wake(z);if(!z->nr&&!z->nw){kfree(z->buf);z->used=0;}}else if(q->type==T_RBF){Fd*f=fdp(q->obj);u32 k2=(u32)(f->size+BSZ-1>>12);if(q->mode&2&&fcap(f)>k2)ftrim(q->obj,k2);if(!f->links){for(int i=0;i<NPATH;i++)if(paths[i].ref&&paths[i].type==T_RBF&&paths[i].obj==q->obj)return;ftrim(q->obj,0);setb(q->obj,0);}}else if(q->type==T_TERM)terms[q->obj].nref--;q->type=0;}
// ファイルや装置を開く。create=1 なら作る
static i32 popen(u32 p,const u8*s,u32 mode,u32 attr,i32 create){Proc*q=&procs[L(p)];u32 par,dt,o,ix;u8 l[56];u32 base=mode&4?q->cxd:q->cwd;i32 e=walk(base,s,&par,l,&dt,&o);if(e)return-e;u32 fd=0;if(dt==T_RBF){if(!l[0]){fd=par;}else fd=dfind(par,l,0);if(create){if(fd){Fd*f=fdp(fd);if(f->attr&A_D||create!=2||!(f->attr&A_W))return-(create==2||f->attr&A_D?E_FNA:E_CEF);ftrim(fd,0);f->size=0;}else{if(!l[0])return-E_BPNam;fd=newfd(attr?attr&0x7f:A_R|A_W|A_PR);if(!fd)return-E_Full;if((e=dadd(par,l,fd)))return-e;}}else if(!fd)return-E_PNNF;Fd*f=fdp(fd);if(f->attr&A_D&&!(mode&128))return-E_FNA;if(!(f->attr&A_D)&&mode&128)return-E_FNA;if(!create&&(mode&1&&!(f->attr&A_R)||mode&2&&!(f->attr&A_W)&&!(f->attr&A_D)))return-E_FNA;}
if(dt==T_TERM&&o==9){for(o=1;o<NTERM&&terms[o].nref;o++);if(o==NTERM)return-E_PthFul;}if(dt==T_TERM&&(e=topen(o)))return-e;if((e=newpath(p,&ix)))return-e;Path*z=&paths[q->path[ix]];z->type=dt;z->mode=mode&131;z->obj=dt==T_RBF?fd:o;if(dt==T_TERM)terms[o].nref++;
if(dt==T_PIPE){u32 k=0;for(;k<64&&pipes[k].used;k++);u32 b=k<64?kalloc(XBUF):0;if(!b){q->path[ix]=0;z->ref=0;return-E_MemFul;}Pipe*w=&pipes[k];zero(w,sizeof*w);w->used=1;w->buf=b;w->cap=XBUF;w->nr=w->nw=1;z->mode=3;z->obj=k;}return ix;}
#define P(n) Path*q=gp(p,n);if(!q)return-E_BPNum
EX(k_open) i32 k_open(u32 p,u32 mode){lock();i32 r=popen(p,xbuf[p],mode,0,0);unlock();return r;}
EX(k_create) i32 k_create(u32 p,u32 mode,u32 attr){lock();i32 r=popen(p,xbuf[p],mode|2,attr,attr&0x100?2:1);unlock();return r;}
EX(k_close) i32 k_close(u32 p,u32 n){lock();p=L(p);if(n>=NPP||!procs[p].path[n]){unlock();return-E_BPNum;}u32 k=procs[p].path[n];procs[p].path[n]=0;pclose(k);unlock();return 0;}
EX(k_dup) i32 k_dup(u32 p,u32 n){lock();Path*q=gp(p,n);i32 r=-E_BPNum;if(q){Proc*z=&procs[L(p)];r=-E_PthFul;for(u32 i=0;i<NPP;i++)if(!z->path[i]){z->path[i]=z->path[n];q->ref++;r=i;break;}}unlock();return r;}
EX(k_ptype) i32 k_ptype(u32 p,u32 n){P(n);return q->type;}
// パイプを 2 つのパスにする (読み用と書き用): 書き用を別の番号へ
EX(k_pipe) i32 k_pipe(u32 p){lock();scpy(xbuf[p],(u8*)"/pipe",8);i32 a=popen(p,xbuf[p],3,0,0);if(a<0){unlock();return a;}u32 ix;i32 e=newpath(p,&ix);if(e){u32 k=procs[L(p)].path[a];procs[L(p)].path[a]=0;pclose(k);unlock();return-e;}Path*r=gp(p,a),*w=gp(p,ix);*w=*r;w->ref=1;r->mode=1;w->mode=2;unlock();return a|ix<<8;}
// 読む。RBF は 1 (鍵をかけたまま、xa から xl バイトを写して k_iodone)。ほかは 0 で xbuf に入っている
EX(k_read) i32 k_read(u32 p,u32 n,u32 max,u32 line){Proc*z=&procs[p];z->calls++;lock();Path*q=gp(p,n);if(!q){unlock();return-E_BPNum;}if(!(q->mode&1)){unlock();return-E_BMode;}z->xl=0;switch(q->type){case T_RBF:{Fd*f=fdp(q->obj);if(q->pos>=f->size){unlock();return-E_EOF;}u32 r,b=bmap(f,(u32)(q->pos>>12),&r),off=q->pos&(BSZ-1);u64 m=(u64)r*BSZ-off;if(m>f->size-q->pos)m=f->size-q->pos;if(m>max)m=max;u8*s=blk(b)+off;if(line)for(u32 i=0;i<m;i++)if(s[i]==10){m=i+1;break;}z->xa=(u32)s;z->xl=m;return 1;}
case T_PIPE:{Pipe*w=&pipes[q->obj];if(max>XBUF)max=XBUF;while(w->rd==w->wr){if(!w->nw||q->mode==3&&w->nr==1&&w->nw==1&&q->ref==1){unlock();return-E_EOF;}if(nap(p,w,-1)<0){unlock();return-E_Signal;}}u32 h=w->wr-w->rd,m=h<max?h:max,o=w->rd%w->cap,a=w->cap-o<m?w->cap-o:m;u8*s=(u8*)w->buf;if(line){for(u32 i=0;i<m;i++)if(s[(w->rd+i)%w->cap]==10){m=i+1;a=w->cap-o<m?w->cap-o:m;break;}}cpy(xbuf[p],s+o,a);cpy(xbuf[p]+a,s,m-a);u32 full=h>w->cap/2;w->rd+=m;if(full||w->rd==w->wr)wake(w);z->xa=(u32)xbuf[p];z->xl=m;unlock();return 0;}
case T_TERM:{Term*t=&terms[q->obj];i32 r;if(line)r=tline(p,t,xbuf[p],max<4096?max:4096);else{r=tget(p,t);if(r>=0){u32 k=0;xbuf[p][k++]=r;while(k<max&&k<4096&&t->krd!=t->kwr){xbuf[p][k++]=t->kq[t->krd];t->krd=(t->krd+1)%KQ;}r=k;}else r=-E_Signal;}if(r>=0){z->xa=(u32)xbuf[p];z->xl=r;r=0;}unlock();return r;}
case T_NIL:unlock();return-E_EOF;}unlock();return-E_BMode;}
// 書く。RBF は 1 (xa へ xl バイトまで写して k_iodone)。ほかは xbuf の n バイトを書き、0 と xl
EX(k_write) i32 k_write(u32 p,u32 n,u32 m){Proc*z=&procs[p];z->calls++;lock();Path*q=gp(p,n);if(!q){unlock();return-E_BPNum;}if(!(q->mode&2)){unlock();return-E_BMode;}z->xl=m;switch(q->type){case T_RBF:{Fd*f=fdp(q->obj);u64 e=q->pos+m;u32 nb=(u32)(e+BSZ-1>>12);if(fcap(f)<nb){i32 r=fgrow(q->obj,nb);if(r){unlock();return-r;}}if(q->pos>f->size){for(u64 a=f->size;a<q->pos;){u32 r,b=bmap(f,(u32)(a>>12),&r),o=a&(BSZ-1),k=BSZ-o;if(k>q->pos-a)k=q->pos-a;zero(blk(b)+o,k);mark(b);a+=k;}f->size=q->pos;}u32 r,b=bmap(f,(u32)(q->pos>>12),&r),off=q->pos&(BSZ-1);u64 k=(u64)r*BSZ-off;if(k>m)k=m;z->xa=(u32)(blk(b)+off);z->xl=k;return 1;}
case T_PIPE:{Pipe*w=&pipes[q->obj];u32 done=0;while(done<m){if(!w->nr){unlock();return-E_Write;}u32 h=w->wr-w->rd,room=w->cap-h;if(!room){wake(w);if(nap(p,w,-1)<0){z->xl=done;unlock();return done?0:-E_Signal;}continue;}u32 k=m-done<room?m-done:room,o=w->wr%w->cap,a=w->cap-o<k?w->cap-o:k;u8*s=(u8*)w->buf;cpy(s+o,xbuf[p]+done,a);cpy(s,xbuf[p]+done+a,k-a);u32 was=h;w->wr+=k;done+=k;if(!was)wake(w);}unlock();return 0;}
case T_TERM:{Term*t=&terms[q->obj];tout(t,xbuf[p],m);unlock();return 0;}case T_NIL:unlock();return 0;}unlock();return-E_BMode;}
EX(k_iodone) void k_iodone(u32 p,u32 n,u32 w){Path*q=gp(p,n);Proc*z=&procs[p];if(w){u32 a=z->xa-disk0>>12,b=z->xa-disk0+z->xl-1>>12;for(;a<=b;a++)mark(a);Fd*f=fdp(q->obj);q->pos+=z->xl;if(q->pos>f->size)f->size=q->pos;f->mtime=now0;mark(q->obj);}else q->pos+=z->xl;unlock();}
EX(k_seek) double k_seek(u32 p,u32 n,double off,u32 wh){lock();Path*q=gp(p,n);double r=-E_BPNum;if(q){if(q->type!=T_RBF)r=-E_UnkSvc;else{Fd*f=fdp(q->obj);double b=wh==1?q->pos:wh==2?f->size:0;b+=off;if(b<0)r=-E_EOF;else{q->pos=(u64)b;r=b;}}}unlock();return r;}
EX(k_time) void k_time(double t){now0=t;}
// ----- 名前の操作 ----- xbuf に名前
static i32 kdel(u32 p,u32 base){u32 par,dt,o,ix;u8 l[56];i32 e=walk(base,xbuf[p],&par,l,&dt,&o);if(e)return-e;if(dt!=T_RBF||!l[0]||l[0]=='.'&&(!l[1]||l[1]=='.'))return-E_BPNam;u32 f=dfind(par,l,&ix);if(!f)return-E_PNNF;Fd*d=fdp(f);if(d->attr&A_D){u32 c=d->size/64;for(u32 i=0;i<c;i++){De*x=dent(d,i);if(x->fd&&!(x->name[0]=='.'&&(!x->name[1]||x->name[1]=='.')))return-E_FNA;}for(int i=1;i<NPROC;i++)if(procs[i].state&&procs[i].state!=P_ZOMB&&(procs[i].cwd==f||procs[i].cxd==f))return-E_FNA;}De*x=dent(fdp(par),ix);x->fd=0;u32 r;mark(bmap(fdp(par),ix/64,&r));unref(f);return 0;}
EX(k_delete) i32 k_delete(u32 p,u32 x){lock();i32 r=kdel(p,x?procs[L(p)].cxd:procs[L(p)].cwd);unlock();return r;}
EX(k_makdir) i32 k_makdir(u32 p){lock();u32 par,dt,o;u8 l[56];i32 e=walk(procs[L(p)].cwd,xbuf[p],&par,l,&dt,&o);if(!e&&(dt!=T_RBF||!l[0]))e=E_BPNam;if(!e)e=mkdirat(par,l);unlock();return-e;}
static void pathof(u32 d,u8*o,u32 max){u8 t[256];u32 e=255;t[e]=0;while(d!=ID->root){u32 up=dfind(d,(u8*)"..",0);if(!up||up==d)break;Fd*f=fdp(up);u32 c=f->size/64;for(u32 i=0;i<c;i++){De*x=dent(f,i);if(x->fd==d&&x->name[0]!='.'){u32 n=len(x->name);if(n+1>e)goto out;e-=n;cpy(t+e,x->name,n);t[--e]='/';break;}}d=up;}
out:scpy(o,(u8*)"/h0",max);if(max>3)scpy(o+3,t+e,max-3);}
EX(k_chgdir) i32 k_chgdir(u32 p,u32 x){lock();Proc*q=&procs[L(p)];i32 e=0;u32 f=resolve(x?q->cxd:q->cwd,xbuf[p],&e);if(!e&&!(fdp(f)->attr&A_D))e=E_BPNam;if(!e){if(x){q->cxd=f;pathof(f,q->cxds,256);}else{q->cwd=f;pathof(f,q->cwds,256);}}unlock();return-e;}
// 名前を変える・移す: xbuf に「前\0後」
EX(k_rename) i32 k_rename(u32 p){lock();u32 a,b,dt,o,ia;u8 la[56],lb[56];u8*s=xbuf[p],*t=s+len(s)+1;Proc*q=&procs[L(p)];i32 e=walk(q->cwd,s,&a,la,&dt,&o);if(!e&&(dt!=T_RBF||!la[0]))e=E_BPNam;if(!e)e=walk(q->cwd,t,&b,lb,&dt,&o);if(!e&&(dt!=T_RBF||!lb[0]))e=E_BPNam;if(!e){u32 f=dfind(a,la,&ia);if(!f)e=E_PNNF;else{u32 g=dfind(b,lb,0);if(g&&g!=f){if(fdp(g)->attr&A_D){b=g;cpy(lb,la,56);if(dfind(b,lb,0))e=E_CEF;}else e=E_CEF;}if(!e){for(u32 d=b;;){if(d==f){e=E_FNA;break;}u32 u=dfind(d,(u8*)"..",0);if(!u||u==d)break;d=u;}}if(!e){De*x=dent(fdp(a),ia);u32 r;if(a==b){scpy(x->name,lb,56);mark(bmap(fdp(a),ia/64,&r));}else{x->fd=0;mark(bmap(fdp(a),ia/64,&r));e=dadd(b,lb,f);if(!e&&fdp(f)->attr&A_D){u32 i;if(dfind(f,(u8*)"..",&i)){dent(fdp(f),i)->fd=b;mark(bmap(fdp(f),i/64,&r));}}}}}}unlock();return-e;}
// ----- GetStt / SetStt ----- 結果は xbuf に
typedef struct{u32 attr,links,nseg,fd;double size,mtime,ctime;}Stat;
EX(k_getstt) i32 k_getstt(u32 p,u32 n,u32 code){lock();Path*q=gp(p,n);i32 r=-E_BPNum;if(q){r=0;switch(code){case 0:{u32*o=(u32*)xbuf[p];o[0]=q->type;o[1]=q->obj;if(q->type==T_TERM){o[2]=terms[q->obj].cols;o[3]=terms[q->obj].rows;o[4]=terms[q->obj].echo;}break;}case 1:if(q->type==T_TERM){Term*t=&terms[q->obj];r=(t->kwr-t->krd+KQ)%KQ;}else if(q->type==T_PIPE)r=pipes[q->obj].wr-pipes[q->obj].rd;else if(q->type==T_RBF)r=q->pos<fdp(q->obj)->size?1:0;break;case 6:r=q->type==T_RBF&&q->pos>=fdp(q->obj)->size;break;
case 15:if(q->type!=T_RBF){r=-E_UnkSvc;break;}{Fd*f=fdp(q->obj);Stat*s=(Stat*)xbuf[p];s->attr=f->attr;s->links=f->links;s->nseg=f->nseg;s->fd=q->obj;s->size=f->size;s->mtime=f->mtime;s->ctime=f->ctime;}break;default:r=-E_UnkSvc;}}unlock();return r;}
EX(k_setstt) i32 k_setstt(u32 p,u32 n,u32 code,u32 v){lock();Path*q=gp(p,n);i32 r=-E_BPNum;if(q){r=0;switch(code){case 0:if(q->type==T_TERM)terms[q->obj].echo=v;break;case 2:if(q->type==T_RBF){Fd*f=fdp(q->obj);if(v<f->size){f->size=v;ftrim(q->obj,(v+BSZ-1)>>12);}else if((r=fgrow(q->obj,(v+BSZ-1)>>12)))r=-r;}break;case 28:if(q->type==T_RBF){Fd*f=fdp(q->obj);f->attr=f->attr&A_D|v&127;mark(q->obj);}break;case 64:if(q->type==T_TERM&&v<NPROC)terms[q->obj].fgm[v>>5]|=1u<<(v&31);break;case 65:if(q->type==T_TERM){Term*t=&terms[q->obj];u32 l=len(xbuf[p]);if(l)hadd(t,xbuf[p],l);else t->hn=t->hp=0;}break;default:r=-E_UnkSvc;}}unlock();return r;}
// 名前で調べる → Stat
EX(k_stat) i32 k_stat(u32 p,u32 x){lock();i32 e=0;u32 f=resolve(x?procs[L(p)].cxd:procs[L(p)].cwd,xbuf[p],&e);if(!e){Fd*d=fdp(f);Stat*s=(Stat*)xbuf[p];s->attr=d->attr;s->links=d->links;s->nseg=d->nseg;s->fd=f;s->size=d->size;s->mtime=d->mtime;s->ctime=d->ctime;}unlock();return-e;}
EX(k_setattr) i32 k_setattr(u32 p,u32 v){lock();i32 e=0;u32 f=resolve(procs[L(p)].cwd,xbuf[p],&e);if(!e){Fd*d=fdp(f);d->attr=d->attr&A_D|v&127;mark(f);}unlock();return-e;}
// ----- モジュール -----
static i32 mlink(u32 p,const u8*n,i32 load){i32 k=mfind(n);if(k<0&&load){i32 e=0;Proc*q=&procs[L(p)];u32 f=resolve(q->cxd,n,&e);if(!f){e=0;f=resolve(q->cwd,n,&e);if(f&&!(fdp(f)->attr&A_E))f=0,e=E_PNNF;}if(!f)return-(e==E_PNNF?E_MNF:e);k=mload(f);}if(k>=0)mods[k].link++;return k<0?k==-1?-E_MNF:k:k;}
EX(k_link) i32 k_link(u32 p,u32 load){lock();i32 r=mlink(p,xbuf[p],load);unlock();return r;}
EX(k_load) i32 k_load(u32 p){lock();i32 e=0;Proc*q=&procs[L(p)];u32 f=resolve(q->cxd,xbuf[p],&e);if(!f){e=0;f=resolve(q->cwd,xbuf[p],&e);}i32 r=f?mload(f):-e;if(r>=0)mods[r].link++;unlock();return r;}
EX(k_unlink) i32 k_unlink(u32 p,i32 k){lock();i32 r=0;if(k<0)k=mfind(xbuf[p]);if(k<0||k>=NMOD||!mods[k].used)r=-E_MNF;else{if(mods[k].link)mods[k].link--;if(!mods[k].link)mkill(k);}unlock();return r;}
_Static_assert(sizeof(Mod)==68,"Mod");
EX(k_modinfo) u32 k_modinfo(u32 k){return(u32)&mods[k];}
EX(k_mods) i32 k_mods(u32 p){lock();u32 n=0;Mod*o=(Mod*)xbuf[p];for(int i=0;i<NMOD;i++)if(mods[i].used)o[n++]=mods[i];unlock();return n;}
// ----- fork ----- xbuf に「名前\0引数」。plen=引数の長さ
// できごとの記録 (画面の「流れ」に使う)
typedef struct{u32 type,pid,ppid,st;double t;u8 name[32];}Ev;static Ev evs[1024];static u32 evn;
static void ev(u32 ty,u32 p,u32 st){Ev*e=&evs[evn%1024];e->type=ty;e->pid=p;e->ppid=procs[p].ppid;e->st=st;e->t=now0;cpy(e->name,procs[p].name,32);evn++;}
EX(m_evs) u32 m_evs(){return(u32)evs;}EX(m_evn) u32 m_evn(){return evn;}
static void kick(){if(idle)idle--;else __sync_fetch_and_add(&want,1);__sync_fetch_and_add(&runseq,1);__builtin_wasm_memory_atomic_notify((int*)&runseq,1);}
static i32 fork_(u32 p,u32 plen,u32 mem){Proc*q=&procs[L(p)];i32 k=mlink(p,xbuf[p],1);if(k<0){return k;}if((mods[k].type>>4)!=1){mods[k].link--;mkill(k);return-E_BTyp;}u32 c=1;for(;c<NPROC&&procs[c].state;c++);if(c==NPROC){mods[k].link--;return-E_PrcFul;}Proc*n=&procs[c];u32 fut=n->fut;zero(n,sizeof*n);n->fut=fut;apf[c]=dlp[c]=0;n->worker=~0u;n->ppid=L(p);n->mod=k;n->prio=q->prio;n->cwd=q->cwd;n->cxd=q->cxd;cpy(n->cwds,q->cwds,256);cpy(n->cxds,q->cxds,256);n->t0=now0;n->mem=mem;scpy(n->name,mods[k].name,32);for(int i=0;i<3;i++)if(q->path[i]){n->path[i]=q->path[i];paths[q->path[i]].ref++;}
u32 o=len(xbuf[p])+1;if(plen>XBUF-1)plen=XBUF-1;for(u32 i=0;i<plen;i++)xbuf[c][i]=xbuf[p][o+i];xbuf[c][plen]=0;n->plen=plen;n->state=P_QUEUE;ev(1,c,0);kick();return c;}
// ----- スレッド ----- 親とメモリーを分け合う、軽いプロセス。番号を持ち、一覧に並び、シグナルも受け取る。arg は始めの場所 (標準ライブラリーが決める)
#define MAXRUN 56                                                // Worker の数の上限より少なく。始まらないスレッドを待って固まらないように
EX(k_thread) i32 k_thread(u32 p,u32 arg){lock();u32 g=L(p),c=0,n=0;for(u32 i=1;i<NPROC;i++)if(!procs[i].state){if(!c)c=i;}else if(procs[i].state!=P_ZOMB)n++;if(!c||n>=MAXRUN){unlock();return-E_PrcFul;}Proc*q=&procs[g],*t=&procs[c];u32 fut=t->fut;zero(t,sizeof*t);t->fut=fut;t->worker=~0u;t->lead=t->ppid=g;t->mod=q->mod;mods[q->mod].link++;t->prio=q->prio;t->t0=now0;t->mem=q->mem;t->xa=arg;scpy(t->name,q->name,32);t->state=P_QUEUE;ev(1,c,0);kick();unlock();return c;}
EX(k_threads) i32 k_threads(u32 p){lock();i32 n=0;for(int i=1;i<NPROC;i++)if(procs[i].state&&procs[i].lead==p)n++;unlock();return n;}
// 追記の印: op 0 消す 1 付ける 2 調べる。fd が -1 なら全部消す
EX(k_app) u32 k_app(u32 p,u32 fd,u32 op){u32*a=&apf[L(p)];if(fd==~0u){*a=0;return 0;}if(fd>31)return 0;if(op==1)__sync_fetch_and_or(a,1u<<fd);else if(!op)__sync_fetch_and_and(a,~(1u<<fd));return*a>>fd&1;}
// 画面側: Worker に止めた印を付ける・消す
EX(m_dead) void m_dead(u32 id,u32 v){if(id<64)__atomic_store_n(&dead[id],v,__ATOMIC_SEQ_CST);}
EX(k_fork) i32 k_fork(u32 p,u32 plen,u32 mem){lock();i32 r=fork_(p,plen,mem);unlock();return r;}
// 今のプロセスを別のモジュールに入れ替える
EX(k_chain) i32 k_chain(u32 p,u32 plen,u32 mem){lock();Proc*q=&procs[p];i32 k=mlink(p,xbuf[p],1);if(k>=0&&(mods[k].type>>4)!=1){mods[k].link--;mkill(k);k=-E_BTyp;}if(k<0){unlock();return k;}if(--mods[q->mod].link==0)mkill(q->mod);q->mod=k;q->icpt=0;q->mem=mem;scpy(q->name,mods[k].name,32);u32 o=len(xbuf[p])+1;for(u32 i=0;i<plen;i++)xbuf[p][i]=xbuf[p][o+i];xbuf[p][plen]=0;q->plen=plen;ev(3,p,0);unlock();return 0;}
// 仕事を待つ (空いている Worker)
EX(k_getwork) i32 k_getwork(u32 w){lock();for(;;){for(int i=1;i<NPROC;i++)if(procs[i].state==P_QUEUE){procs[i].state=P_RUN;procs[i].worker=w;unlock();return i;}u32 s=runseq;unlock();__builtin_wasm_memory_atomic_wait32((int*)&runseq,s,-1);lock();}}
// Worker が足りないぶんの調整: 起動した Worker が最初に取るとき want を減らす
EX(k_newworker) void k_newworker(){lock();if(want)want--;else idle++;unlock();}
static void pexit(u32 p,u32 st){Proc*q=&procs[p];ev(2,p,st);for(u32 i=0;i<NPP;i++)if(q->path[i]){u32 k=q->path[i];q->path[i]=0;pclose(k);}if(mods[q->mod].used&&mods[q->mod].link){mods[q->mod].link--;if(!mods[q->mod].link)mkill(q->mod);}for(int i=1;i<NPROC;i++)if(procs[i].state&&procs[i].ppid==p){procs[i].ppid=0;if(procs[i].lead==p)procs[i].lead=i;if(procs[i].state==P_ZOMB)procs[i].state=P_FREE;}for(int i=0;i<NTERM;i++)terms[i].fgm[p>>5]&=~(1u<<(p&31));q->status=st;if(q->ppid&&!q->lead){q->state=P_ZOMB;wake(&procs[q->ppid].status);}else q->state=P_FREE;}
EX(k_exit) void k_exit(u32 p,u32 st,u32 back){lock();pexit(p,st);if(back){if(want)want--;else idle++;}unlock();}
EX(k_wait) i32 k_wait(u32 p){lock();Proc*q=&procs[L(p)];u32 g=L(p);for(;;){i32 any=0;for(int i=1;i<NPROC;i++)if(procs[i].state&&procs[i].ppid==g&&!procs[i].lead){any=1;if(procs[i].state==P_ZOMB){u32 s=procs[i].status;procs[i].state=P_FREE;unlock();return i|s<<8;}}if(!any){unlock();return-E_NoChld;}if(nap(p,&q->status,-1)<0){unlock();return-E_Signal;}}}
EX(k_sleep) i32 k_sleep(u32 p,double ms){Proc*q=&procs[p];lock();if(!q->sig){nap(p,&q->sigt,ms<=0?-1:(i64)(ms*1e6));}unlock();return 0;}
static i32 ksend(u32 to,u32 sig){if(to>=NPROC||!to||!procs[to].state||procs[to].state==P_ZOMB)return E_IPrcID;Proc*q=&procs[to];if(sig==1){if(!q->sig&&q->wait){q->wait=0;__sync_fetch_and_add(&q->fut,1);__builtin_wasm_memory_atomic_notify((int*)&q->fut,1);}return 0;}if(!sig)q->icpt=0;q->sig=sig?sig:0x100;q->sigt=0;__sync_fetch_and_add(&q->fut,1);__builtin_wasm_memory_atomic_notify((int*)&q->fut,1);return 0;}
EX(k_send) i32 k_send(u32 p,u32 to,u32 sig){lock();i32 r=0;if(!to){for(int i=2;i<NPROC;i++)if(i!=p&&i!=L(p)&&!procs[i].lead&&procs[i].state==P_RUN)ksend(i,sig);}else r=ksend(to,sig);unlock();return-r;}
EX(k_icpt) void k_icpt(u32 p,u32 f){procs[p].icpt=f;}
// 届いているシグナルを取り出す
EX(k_getsig) u32 k_getsig(u32 p){lock();u32 s=procs[p].sig;procs[p].sig=0;unlock();return s;}
EX(k_setprio) i32 k_setprio(u32 p,u32 to,u32 v){lock();i32 r=0;if(to<NPROC&&procs[to].state)procs[to].prio=v;else r=-E_IPrcID;unlock();return r;}
EX(k_crc) u32 k_crc(u32 a,u32 n){return crc32((u8*)a,n);}
EX(k_crcs) u32 k_crcs(u32 c,u32 a,u32 n){return crcs(c,(u8*)a,n);}
EX(k_diskinfo) i32 k_diskinfo(u32 p){u32*o=(u32*)xbuf[p];o[0]=ID->blocks;o[1]=ID->free;o[2]=BSZ;o[3]=k_heapfree();o[4]=heap1-heap0;o[5]=__builtin_wasm_memory_size(0);o[6]=idle;scpy((u8*)(o+8),ID->name,32);return 0;}
// ===== 画面側から呼ぶもの (鍵は回って待つ) =====
EX(m_init) u32 m_init(u32 heapmb,u32 maxpages){heap0=(u32)__heap_base+65535&~65535;heap1=heap0+(heapmb<<20);disk0=heap1;((Hb*)heap0)->size=heap1-heap0;((Hb*)heap0)->free=1;Proc*q=&procs[0];q->state=P_RUN;q->prio=128;return disk0;}
EX(m_format) i32 m_format(u32 blocks){if(!need(70))return-1;zero((void*)disk0,64*BSZ);Ident*d=ID;cpy(d->magic,"NEO9RBF1",8);d->blocks=blocks;d->bsz=BSZ;d->map=1;d->mapn=(blocks+32767)/32768;d->free=blocks;d->made=now0;scpy(d->name,(u8*)"NEO9",32);d->hint=1;if(!need(d->mapn+2))return-1;zero(blk(1),d->mapn*BSZ);for(u32 i=0;i<=d->mapn;i++)setb(i,1),mark(i);u32 r=newfd(A_D|0x3f);d->root=r;dadd(r,(u8*)"..",r);dadd(r,(u8*)".",r);mark(0);return 0;}
// ----- 起動のときの点検 ----- 保存の途中でページが閉じると、どのファイルのものでもない領域が残る。根からたどり、空き表を実際の使い方に合わせる → 取り戻したブロックの数。おかしな所があれば何も変えずに -1
static u8*cbit;static u32 cbad;
static i32 inmem(u32 b){return b<ID->blocks&&(disk0>>16)+((b+1)*BSZ+65535>>16)<=__builtin_wasm_memory_size(0);}
static i32 take(u32 b,u32 n){u32 N=ID->blocks;if(!n||b>=N||n>N-b)return 0;for(;n--;b++){if(cbit[b>>3]>>(b&7)&1)return 0;cbit[b>>3]|=1<<(b&7);}return 1;}
static void cwalk(u32 fd,u32 dep){Fd*f=fdp(fd);if(f->nseg>500||dep>100){cbad++;return;}for(u32 i=0;i<f->nseg;i++)if(!take(f->seg[i].lsn,f->seg[i].n)||f->attr&A_D&&!inmem(f->seg[i].lsn+f->seg[i].n-1)){cbad++;return;}if(f->size>(u64)fcap(f)*BSZ){cbad++;return;}if(!(f->attr&A_D))return;
u32 c=f->size/64;for(u32 i=0;i<c&&!cbad;i++){u32 b=dent(f,i)->fd;if(!b)continue;if(!inmem(b)){cbad++;return;}if(cbit[b>>3]>>(b&7)&1)continue;take(b,1);cwalk(b,dep+1);}}
EX(m_check) i32 m_check(){Ident*d=ID;u32 N=d->blocks,z=d->mapn*BSZ,r=0,u=0;if(!N||N>262144||d->mapn<(N+32767)/32768||d->mapn>64||!inmem(d->map+d->mapn-1)||!inmem(d->root)||!(cbit=(u8*)kalloc(z)))return-1;zero(cbit,z);cbad=0;if(!take(0,1)||!take(d->map,d->mapn)||!take(d->root,1))cbad++;else cwalk(d->root,0);
if(!cbad){for(u32 b=0;b<N;b++){u32 n=cbit[b>>3]>>(b&7)&1;u+=n;if(n!=(u32)used(b)){if(!n)r++;setb(b,n);}}d->free=N-u;d->hint=1;mark(0);}kfree((u32)cbit);return cbad?-1:(i32)r;}
// ディスクを広げる。空き表が足りなければ、新しい所に作り直す
EX(m_grow) i32 m_grow(u32 n){Ident*d=ID;u32 N=d->blocks,k=(n+32767)/32768,om=d->map,on=d->mapn;if(n>262144)return-1;if(n<=N)return 0;if(k<=on){d->blocks=n;d->free+=n-N;mark(0);return 1;}if(n<N+k||!need(N+k-1))return-1;zero(blk(N),k*BSZ);cpy(blk(N),blk(om),on*BSZ);d->map=N;d->mapn=k;d->blocks=n;d->free+=n-N;for(u32 i=0;i<k;i++)setb(N+i,1),mark(N+i);for(u32 i=0;i<on;i++)setb(om+i,0);mark(0);return 1;}
EX(m_mount) i32 m_mount(){Ident*d=ID;static const char M[]="NEO9RBF1";for(int i=0;i<8;i++)if(d->magic[i]!=M[i])return-1;Proc*q=&procs[0];q->cwd=q->cxd=d->root;pathof(d->root,q->cwds,256);i32 e=0;u32 f=resolve(d->root,(u8*)"CMDS",&e);if(f){q->cxd=f;pathof(f,q->cxds,256);}return 0;}
EX(m_mkdir) i32 m_mkdir(){m_lock();u32 par,dt,o;u8 l[56];i32 e=walk(ID->root,xbuf[0],&par,l,&dt,&o);if(!e)e=mkdirat(par,l);unlock();return e;}
// ファイルを作り、n バイト分の場所を用意する → FD (続いていないこともあるので m_fmap で写す)
EX(m_put) i32 m_put(u32 n,u32 attr){m_lock();u32 par,dt,o;u8 l[56];i32 e=walk(ID->root,xbuf[0],&par,l,&dt,&o);if(e||!l[0]){unlock();return-(e?e:E_BPNam);}u32 f=dfind(par,l,0);if(f){if(fdp(f)->attr&A_D){unlock();return-E_FNA;}ftrim(f,0);fdp(f)->attr=attr;}else{f=newfd(attr);if(!f){unlock();return-E_Full;}if((e=dadd(par,l,f))){unlock();return-e;}}if((e=fgrow(f,n+BSZ-1>>12))){ftrim(f,0);fdp(f)->size=0;unlock();return-e;}ftrim(f,n+BSZ-1>>12);fdp(f)->size=n;fdp(f)->mtime=now0;mark(f);unlock();return f;}
EX(m_find) i32 m_find(){m_lock();i32 e=0;u32 f=resolve(ID->root,xbuf[0],&e);unlock();return e?-e:(i32)f;}
EX(m_fdp) u32 m_fdp(u32 f){return(u32)fdp(f);}
EX(m_mark) void m_mark(u32 a,u32 n){if(!n)return;u32 x=a-disk0>>12,y=a-disk0+n-1>>12;for(;x<=y;x++)mark(x);}
EX(m_del) i32 m_del(){m_lock();i32 r=kdel(0,ID->root);unlock();return r;}
EX(m_fork) i32 m_fork(u32 plen,u32 term){m_lock();Proc*q=&procs[0];i32 r=topen(term);unlock();if(r)return-r;m_lock();for(int i=0;i<3;i++){u32 k=1;for(;k<NPATH&&paths[k].ref;k++);zero(&paths[k],sizeof(Path));paths[k].ref=1;paths[k].type=T_TERM;paths[k].mode=3;paths[k].obj=term;terms[term].nref++;q->path[i]=k;}
r=fork_(0,plen,0);for(int i=0;i<3;i++){u32 k=q->path[i];q->path[i]=0;pclose(k);}unlock();return r;}
EX(m_key) void m_key(u32 i,u32 c){m_lock();Term*t=&terms[i];if(t->used){if((c==3||c==5)&&t->echo){t->krd=t->kwr;for(int p=1;p<NPROC;p++)if(procs[p].state==P_RUN&&(t->fgm[p>>5]>>(p&31)&1||procs[p].wait==(u32)&t->krd))ksend(p,c==3?3:2);}else{tkey(t,c);wake(&t->krd);}}unlock();}
EX(m_resize) void m_resize(u32 i,u32 c,u32 r){m_lock();Term*t=&terms[i];if(c>TW-2)c=TW-2;if(c<20)c=20;if(r<4)r=4;if(r>200)r=200;if(t->used&&(c!=t->cols||r!=t->rows)){u32 o=t->rows;if(r<o){if(t->y>=r){u32 s=t->y-r+1;t->base=(t->base+s)%TH;t->lines+=s;t->y-=s;}}else{u32 a=r-o;if(a>t->lines)a=t->lines;t->base=(t->base+TH-a)%TH;t->lines-=a;t->y+=a;t->rows=r;for(u32 y=o+a;y<r;y++)tblank(t,y,0,TW);}t->rows=r;t->cols=c;t->top=0;t->bot=r-1;if(t->x>=c)t->x=c-1;t->wrap=0;t->seq++;}else if(!t->used){t->cols=c;t->rows=r;}unlock();}
EX(m_echo) void m_echo(u32 i,u32 n){m_lock();if(terms[i].used)tout(&terms[i],xbuf[0],n);unlock();}
// 止まらないプロセスを片付ける。鍵を持ったまま Worker を止めてから呼ぶ
EX(m_reap) void m_reap(u32 p,u32 st){if(procs[p].state==P_RUN)pexit(p,st);else if(procs[p].state==P_QUEUE){pexit(p,st);if(want)want--;else idle++;}}
EX(m_send) i32 m_send(u32 p,u32 s){m_lock();i32 r=ksend(p,s);unlock();return r;}
EX(m_mods) u32 m_mods(){return(u32)mods;}
EX(m_msize) u32 m_msize(){return sizeof(Mod);}
