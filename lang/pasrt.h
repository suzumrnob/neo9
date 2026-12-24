// Pascal の実行時の部品。文字列は「長さ 1 バイト + 中身」、集合は 32 バイト
#include <os9.h>
#define F static
#define FI static inline
// 別のモジュールの手続き (external 'gfx')
F __attribute__((noinline,cold)) int _xl(int*p,const char*m,const char*n){int k=F_Link(m);if(k<0)die(k,m);int e=F_Entry(k,n);if(e<0)die(e,n);return*p=e;}
FI const char*_xz(const u8*s){static char b[4][257];static int k;char*o=b[k=(k+1)&3];memcpy(o,s+1,s[0]);o[s[0]]=0;return o;}
F int _ac;F char**_av;F int _ior;
__attribute__((noinline,noreturn,cold)) F void _halt(int c);
__attribute__((noinline,cold)) F void _rte(int n);
// ----- 数 -----
FI int _rg(int v,int a,int b,int n){if(v<a||v>b)_rte(n);return v;}
FI int _idv(int a,int b){if(!b)_rte(2);return b==-1?-a:a/b;}FI int _imd(int a,int b){if(!b)_rte(2);return b==-1?0:a%b;}
FI int _shl(int a,int b){return b<0||b>31?0:a<<b;}FI int _shr(int a,int b){return b<0||b>31?0:(int)((u32)a>>b);}
FI double _rdv(double a,double b){if(b==0)_rte(2);return a/b;}FI double _rsq(double a){return a*a;}FI int _isq(int a){return a*a;}FI double _rfr(double a){return a-__builtin_trunc(a);}
FI int _trn(double v){if(!(v<2147483648.&&v>-2147483649.))_rte(0x92);return(int)v;}FI int _rnd1(double v){return _trn(v<0?v-.5:v+.5);}
FI int _swp(int a){return(a<<8&0xff00)|(a>>8&255);}FI int _upc(int c){return c>='a'&&c<='z'?c-32:c;}
FI double _arctan(double x){return atan(x);}FI double _cos(double x){return cos(x);}FI double _sin(double x){return sin(x);}FI double _exp(double x){double r=exp(x);if(r>1.7e308)_rte(1);return r;}FI double _ln(double x){if(x<=0)_rte(4);return log(x);}FI double _sqrt(double x){if(x<0)_rte(3);return sqrt(x);}
F u64 _seed=88172645463325252ull;FI u64 _rn(void){_seed^=_seed<<13;_seed^=_seed>>7;_seed^=_seed<<17;return _seed;}FI double _rnd(void){return(double)(_rn()>>11)/9007199254740992.;}FI int _rni(int n){return n<=0?0:(int)((_rn()>>33)%(u32)n);}F void _randomize(void){_seed^=(u64)(F_Time()*1000)*0x9e3779b97f4a7c15ull;_rn();}
// ----- 文字列 -----
FI u8*_asg(u8*d,int m,const u8*s){int n=*s;if(n>m)n=m;if(d!=s)memmove(d+1,s+1,n);*d=n;return d;}
FI u8*_app(u8*d,int m,const u8*s){int k=*d,n=*s;if(n>m-k)n=m-k;memmove(d+1+k,s+1,n);*d=k+n;return d;}FI u8*_apc(u8*d,int m,int c){int k=*d;if(k<m)d[k+1]=c,*d=k+1;return d;}
FI u8*_c2s(u8*t,int c){t[0]=1;t[1]=c;return t;}FI u8*_a2s(u8*t,const void*a,int n){t[0]=n;memcpy(t+1,a,n);return t;}
FI int _scmp(const u8*a,const u8*b){int n=*a<*b?*a:*b,r=memcmp(a+1,b+1,n);return r?r:*a-*b;}FI int _seq(const u8*a,const u8*b){return*a!=*b||memcmp(a+1,b+1,*a);}
F u8*_cpy(u8*t,const u8*s,int i,int n,int m){if(i<1||i>255)_rte(0x11);int l=*s-i+1;if(l<0)l=0;if(n<0)n=0;if(n>l)n=l;if(n>m)n=m;memmove(t+1,s+i,n);*t=n;return t;}
F int _pos(const u8*a,const u8*b){int n=*a;if(!n)return 0;for(int i=1;i+n-1<=*b;i++)if(b[i]==a[1]&&!memcmp(b+i,a+1,n))return i;return 0;}
F void _del(u8*s,int i,int n){if(i<1||i>255)_rte(0x11);int l=*s;if(i>l||n<=0)return;if(n>l-i+1)n=l-i+1;memmove(s+i,s+i+n,l-i-n+1);*s=l-n;}
F void _insert(const u8*a,char*d0,int m,int i){u8*d=(u8*)d0,t[256];if(i<1||i>255)_rte(0x11);int l=*d;if(i>l)i=l+1;int k=l-i+1;memcpy(t,d+i,k);int n=*a;if(i-1+n>m)n=m-i+1;memcpy(d+i,a+1,n);if(i-1+n+k>m)k=m-(i-1+n);memcpy(d+i+n,t,k);*d=i-1+n+k;}
// ----- 集合 -----
FI int _sin1(int v,const u8*s){return(u32)v<256&&s[v>>3]>>(v&7)&1;}FI u8*_sad(u8*t,int a,int b,int r){if(!r)b=a;for(;a<=b;a++)if((u32)a<256)t[a>>3]|=1<<(a&7);return t;}
#define SOP(n,o) FI u8*n(u8*t,const u8*a,const u8*b){u64 x[4],y[4];memcpy(x,a,32);memcpy(y,b,32);for(int i=0;i<4;i++)x[i]=x[i] o y[i];memcpy(t,x,32);return t;}
SOP(_sor,|)SOP(_san,&)SOP(_ssu,&~)
FI int _sle(const u8*a,const u8*b){for(int i=0;i<32;i++)if(a[i]&~b[i])return 0;return 1;}FI u8*_sxp(u8*t,const void*a,int lo,int z){memset(t,0,32);memcpy(t+lo,a,z);return t;}
// ----- ファイル ----- 変数 128 バイトの中身
typedef struct{int fd,mode,rsz,n,p,eof,cr;double pos;char*buf,*name;int flg,tty;}PF; // mode: 0 閉じている 1 読む 2 書く 3 両方  flg: 1 決まったファイル 2 Kbd 4 Lst
_Static_assert(sizeof(PF)<=128,"PF");
#define BZ 16384
F char _bi[4100],_bo[8192];
#define DEV(n,...) F PF n={__VA_ARGS__};
DEV(_Qinput,.fd=0,.mode=1,.buf=_bi,.flg=1,.tty=-1)DEV(_Qoutput,.fd=1,.mode=2,.buf=_bo,.flg=1,.tty=-1)DEV(_Qkbd,.fd=0,.mode=1,.flg=3)DEV(_Qlst,.fd=-1,.mode=2,.flg=5)DEV(_Qaux,.mode=0,.flg=1)
#define _Qcon _Qoutput
#define _Qtrm _Qoutput
#define _Qusr _Qoutput
F PF*_of[64];F int _nof;
F void _flw(PF*f){if(f->mode==2&&f->n&&f->buf){char*p=f->buf;int n=f->n;f->n=0;while(n>0){int r=I_Write(f->fd,p,n);if(r<=0){_ior=0xf0;return;}p+=r;n-=r;}}}
F void _flo(void){_flw(&_Qoutput);}
F const char*_iom(int n){switch(n){case 1:return"File does not exist";case 2:return"File not open for input";case 3:return"File not open for output";case 4:return"File not open";case 0x10:return"Error in numeric format";case 0x91:return"Seek beyond end-of-file";case 0x99:return"Unexpected end-of-file";case 0xf0:return"Disk write error";case 0xf1:return"Directory is full";}return"";}
F const char*_rtm(int n){switch(n){case 1:return"Floating point overflow";case 2:return"Division by zero attempted";case 3:return"Sqrt argument error";case 4:return"Ln argument error";case 0x11:return"Invalid string index";case 90:return"Index out of range";case 91:return"Scalar or subrange out of range";case 0x92:return"Out of integer range";case 0xff:return"Heap/stack collision";}return"";}
F void _halt(int c){_flo();for(int i=0;i<_nof;i++)if(_of[i])_flw(_of[i]);exit(c);}
F const char*_rtj(int n){switch(n){case 1:return"  数が大きすぎて表せません\n";case 2:return"  0 で割りました。割る数が 0 にならないか確かめてください\n";case 3:return"  負の数の平方根は計算できません\n";case 4:return"  Ln に渡せるのは 0 より大きい数だけです\n";case 17:return"  文字列の位置が範囲の外です。長さを確かめてください\n";case 90:return"  配列の範囲の外です。添字と配列の大きさを確かめてください\n";case 91:return"  その型の範囲に入らない値です\n";case 146:return"  整数に入らない大きさの数です\n";case 255:return"  メモリーが足りません\n  自分を呼び続けている手続きがないか確かめてください\n";}return"";}
F const char*_ioj(int n){switch(n){case 1:return"  その名前のファイルはありません。つづりを確かめてください\n";case 2:return"  読むために開いていません。先に Reset を実行してください\n";case 3:return"  書くために開いていません。先に Rewrite を実行してください\n";case 4:return"  開いていません。先に Reset か Rewrite を実行してください\n";case 16:return"  数として読めない文字です\n";case 145:return"  ファイルの終わりより先へ Seek しました\n";case 153:return"  ファイルの終わりより先を読みました\n  Eof で確かめてから読んでください\n";case 240:return"  書き込めません。ディスクの空きを確かめてください (free)\n";case 241:return"  ファイルを作れません。場所と名前を確かめてください\n";}return"";}
F void _rte(int n){_flo();fprintf(stderr,"\nRun-time error %02X: %s\n%sProgram aborted\n",n==90?0x90:n==91?0x91:n,_rtm(n),_rtj(n));_halt(0x101);}
FI int _iorr(void){int n=_ior;_ior=0;return n;}
__attribute__((noinline,cold)) F void _ioer(void){_flo();fprintf(stderr,"\nI/O error %02X: %s\n%sProgram aborted\n",_ior,_iom(_ior),_ioj(_ior));_halt(0x101);}
FI void _iock(void){if(_ior)_ioer();}
F void _pinit(void){Opt o;_Qoutput.tty=I_GetStt(1,SS_Opt,&o)>=0&&o.type==3;_Qinput.tty=I_GetStt(0,SS_Opt,&o)>=0&&o.type==3;}
FI void _oc(PF*f,int c){if(f->mode!=2){if(!_ior)_ior=f->mode?3:4;return;}if(!f->buf)f->buf=malloc(BZ);if(f->fd<0&&f->flg&4)f->fd=I_Create("/h0/USER/LST.txt",2,0x10b);f->buf[f->n++]=c;if(f->n>=(f==&_Qoutput?(int)sizeof _bo:BZ))_flw(f);}
F void _wC(PF*f,int c,int w){while(--w>0)_oc(f,' ');if(c==13){f->cr=1;return;}if(f->cr){f->cr=0;if(c!=10&&c!=13)_oc(f,13);}_oc(f,c);if(c==10&&f->tty)_flw(f);}
F void _wL(PF*f){f->cr=0;_oc(f,10);if(f->tty>0)_flw(f);}
F void _wM(PF*f,const char*s,int n,int w){while(w-->n)_oc(f,' ');for(int i=0;i<n;i++)_wC(f,s[i]&255,0);}
F void _wS(PF*f,const u8*s,int w){_wM(f,(char*)s+1,*s,w);}
F int _its(int v,char*b){u32 u=v<0?-(u32)v:v;char t[12];int i=0,n=0;do t[i++]='0'+u%10;while(u/=10);if(v<0)b[n++]='-';while(i)b[n++]=t[--i];return n;}
F void _wI(PF*f,int v,int w){char b[14];_wM(f,b,_its(v,b),w);}F void _wB(PF*f,int v,int w){if(v)_wM(f,"TRUE",4,w);else _wM(f,"FALSE",5,w);}
F int _rts(double v,int w,int d,char*b){if(d<0){int k=w<18?w-7:w-8;if(k<1)k=1;if(k>16)k=16;return snprintf(b,400,v<0?"%.*E":" %.*E",k,v);}if(d<=12&&fabs(v)<1e12)v*=1+4e-16;int n=snprintf(b,400,"%.*f",d>60?60:d,v);if(*b=='-'&&strspn(b+1,"0.")==(size_t)n-1)memmove(b,b+1,n--);return n;}
F void _wR(PF*f,double v,int w,int d){char b[400];_wM(f,b,_rts(v,w,d,b),w);}
F void _stri(int v,int w,char*d,int m){char b[300];int n=_its(v,b),k=0;u8*o=(u8*)d;while(w-->n&&k<m)o[++k]=' ';for(int i=0;i<n&&k<m;i++)o[++k]=b[i];*o=k;}
F void _fmtr(double v,int w,int d,char*o0,int m){char b[400];int n=_rts(v,w,d,b),k=0;u8*o=(u8*)o0;while(w-->n&&k<m)o[++k]=' ';for(int i=0;i<n&&k<m;i++)o[++k]=b[i];*o=k;}
// ----- 読む ----- 行の終わりは 13、ファイルの終わりは 26
F int _fill(PF*f){if(f->eof)return 0;if(f->mode!=1){if(!_ior)_ior=f->mode?2:4;return 0;}if(!f->buf)f->buf=malloc(BZ);if(f==&_Qinput){_flo();int n=I_ReadLn(0,f->buf,4096);if(n==-E_Signal)exit(0x203);f->n=n>0?n:0;}else{int n=I_Read(f->fd,f->buf,BZ);f->n=n>0?n:0;}f->p=0;if(!f->n)f->eof=1;return f->n;}
FI int _pk(PF*f){if(f->flg&2)return-2;if(f->p>=f->n&&!_fill(f))return 26;int c=(u8)f->buf[f->p];return c==10?13:c;}
FI void _nx(PF*f){if(f->p<f->n)f->p++;}
F int _rC(PF*f){if(f->flg&2){u8 c;_flo();I_SetStt(0,SS_Opt,0);int r=I_Read(0,&c,1);I_SetStt(0,SS_Opt,1);if(r==-E_Signal)exit(0x203);if(r<=0)return 26;if(c==3)exit(0x203);return c==10?13:c;}int c=_pk(f);_nx(f);return c;}
F void _rS(PF*f,u8*s,int m){int n=0,c;while((c=_pk(f))!=13&&c!=26){if(n<m)s[++n]=c;_nx(f);}*s=n;}
F void _rL(PF*f){int c;do{c=_pk(f);_nx(f);}while(c!=13&&c!=26);}
F int _wd(PF*f,char*b){int n=0,c;while((c=_pk(f))==' '||c==9||c==13)_nx(f);if(c==26)return 0;while((c=_pk(f))>' '&&c!=26){if(n<62)b[n++]=c;_nx(f);}b[n]=0;return n;}
F int _vn(const char*s,int n,double*v,int real){char b[64],*e;int i=0;while(i<n&&s[i]==' ')i++;int st=i,k=0;for(;i<n&&k<62;i++)b[k++]=s[i];b[k]=0;if(!k)return n+1;if(b[0]=='$'){long long h=0;for(i=1;b[i];i++){int c=b[i]|32,d=c>='0'&&c<='9'?c-48:c>='a'&&c<='f'?c-87:-1;if(d<0)return st+i+1;h=h*16+d;}*v=(int)h;return 0;}
if(real){for(i=0;b[i];i++)if(!strchr("0123456789.+-eE",b[i]))return st+i+1;*v=strtod(b,&e);return*e||e==b?st+(int)(e-b)+1:0;}long long x=0;i=0;int m=0;if(b[0]=='-'||b[0]=='+')m=b[i++]=='-';if(!b[i])return st+i+1;for(;b[i];i++){if(b[i]<'0'||b[i]>'9')return st+i+1;x=x*10+b[i]-'0';if(x>2147483648ll)return st+i+1;}*v=m?-x:x;return 0;}
F int _rI(PF*f,int*p){char b[64];double v;int n=_wd(f,b);if(!n)return 0;if(_vn(b,n,&v,0)){_ior=0x10;return 0;}*p=(int)v;return 1;}F int _rR(PF*f,double*p){char b[64];int n=_wd(f,b);if(!n)return 0;if(_vn(b,n,p,1)){_ior=0x10;return 0;}return 1;}
F int _valr(const u8*s,double*v){return _vn((char*)s+1,*s,v,1);}F int _vali(const u8*s,int*v){double d;int r=_vn((char*)s+1,*s,&d,0);if(!r)*v=(int)d;return r;}
FI int _eof(PF*f){return _pk(f)==26;}FI int _eoln(PF*f){int c=_pk(f);return c==13||c==26;}F int _seekeof(PF*f){int c;while((c=_pk(f))<=32&&c!=26)_nx(f);return c==26;}F int _seekeoln(PF*f){int c;while((c=_pk(f))==' '||c==9)_nx(f);return c==13||c==26;}
// ----- ファイルの操作 -----
F void _fcl(PF*f){if(f->mode&&!(f->flg&1)){_flw(f);I_Close(f->fd);f->mode=0;for(int i=0;i<_nof;i++)if(_of[i]==f)_of[i]=0;}}
F void _assign(PF*f,const u8*s){if(f->flg&1)return;f->name=malloc(*s+1);memcpy(f->name,s+1,*s);f->name[*s]=0;while(*f->name&&f->name[strlen(f->name)-1]==' ')f->name[strlen(f->name)-1]=0;f->mode=0;f->fd=-1;f->buf=0;f->flg=0;f->tty=0;}
F void _open(PF*f,int k,int w){if(f->flg&1){f->p=f->n=f->eof=0;return;}_fcl(f);if(!f->name){_ior=4;return;}const char*n=f->name;PF*d=0;if(!strcasecmp(n,"con:")||!strcasecmp(n,"trm:")||!*n)n="/term";else if(!strcasecmp(n,"kbd:"))n="/term";else if(!strcasecmp(n,"lst:"))n="/h0/USER/LST.txt";(void)d;int fd=w?I_Create(n,k?3:2,0x10b):I_Open(n,k?3:1);if(fd==-E_FNA&&!w)fd=I_Open(n,1);if(fd<0){_ior=w?0xf1:1;return;}f->fd=fd;f->rsz=k<0?-k:k;f->n=f->p=f->eof=0;f->pos=0;f->cr=0;f->mode=k?3:w?2:1;Opt o;f->tty=I_GetStt(fd,SS_Opt,&o)>=0&&o.type==3;int i=0;for(;i<_nof&&_of[i];i++);if(i<64){_of[i]=f;if(i==_nof)_nof++;}}
F void _close(PF*f){_flw(f);_fcl(f);}F void _flush(PF*f){_flw(f);}F void _erase(PF*f){if(f->name&&I_Delete(f->name,1)<0)_ior=1;}F void _rename(PF*f,const u8*s){char b[260];memcpy(b,s+1,*s);b[*s]=0;if(I_Rename(f->name,b)<0){_ior=1;return;}f->name=strdup(b);}
F int _fsize(PF*f){Stat s;if(!f->mode){_ior=4;return 0;}I_GetStt(f->fd,SS_FD,&s);return(int)(s.size/f->rsz);}FI int _fpos(PF*f){return(int)(f->pos/f->rsz);}FI int _eofb(PF*f){return _fpos(f)>=_fsize(f);}
F void _seek(PF*f,int n){if(!f->mode){_ior=4;return;}if(n<0||n>_fsize(f)){_ior=0x91;return;}f->pos=(double)n*f->rsz;I_Seek(f->fd,f->pos,0);}
F void _brw(PF*f,int a,int w){if(!f->mode){_ior=4;return;}int r=w?I_Write(f->fd,(void*)a,f->rsz):I_Read(f->fd,(void*)a,f->rsz);if(r!=f->rsz){_ior=w?0xf0:0x99;return;}f->pos+=r;}
F void _blk(PF*f,int a,int n,int res,int w){if(!f->mode){_ior=4;return;}int z=n*128;int r=w?I_Write(f->fd,(void*)a,z):I_Read(f->fd,(void*)a,z);if(r<0)r=0;if(!w&&r%128){memset((char*)a+r,26,128-r%128);r+=128-r%128;}f->pos+=r;if(res)*(int*)res=r/128;else if(r!=z)_ior=w?0xf0:0x99;}
F void _blkrd(PF*f,int a,int n,int r){_blk(f,a,n,r,0);}F void _blkwr(PF*f,int a,int n,int r){_blk(f,a,n,r,1);}
F void _execf(PF*f){if(!f->name){_ior=1;return;}_flo();int r=F_Chain(f->name,"",0,0);if(r<0)_ior=1;}
// ----- メモリー -----
#ifdef PMARK
typedef struct Hd{struct Hd*nx,*pv;}Hd;F Hd*_hd;
F void _getm(char*p,int n){Hd*h=malloc(sizeof(Hd)+n);if(!h)_rte(0xff);h->nx=_hd;h->pv=0;if(_hd)_hd->pv=h;_hd=h;*(char**)p=(char*)(h+1);}F void _freem(char*p,int n){char*q=*(char**)p;if(!q)return;Hd*h=(Hd*)q-1;if(h->pv)h->pv->nx=h->nx;else _hd=h->nx;if(h->nx)h->nx->pv=h->pv;free(h);}
F char*_mark(void){return(char*)_hd;}F void _release(char*p){while(_hd&&(char*)_hd!=p){Hd*h=_hd;_hd=h->nx;if(_hd)_hd->pv=0;free(h);}}
#else
FI void _getm(char*p,int n){char*q=malloc(n?n:1);if(!q)_rte(0xff);*(char**)p=q;}FI void _freem(char*p,int n){free(*(char**)p);}
#endif
F int _memavl(void){return 0x7fffffff;}
#define _maxavl _memavl
F u8*_pst(u8*t,int n){const char*s=n>=0&&n<_ac?_av[n]:"";int l=strlen(s);if(l>255)l=255;*t=l;memcpy(t+1,s,l);return t;}
// ----- 画面 -----
F void _esc(const char*s){while(*s)_oc(&_Qoutput,*s++);}F void _gxy(int x,int y){char b[40];sprintf(b,"\x1b[%d;%dH",y,x);_esc(b);}F void _clrscr(void){_esc("\x1b[2J\x1b[H");}F void _clreol(void){_esc("\x1b[K");}F void _insline(void){_esc("\x1b[L");}F void _delline(void){_esc("\x1b[M");}F void _crtinit(void){}F void _crtexit(void){}F void _lowvideo(void){_esc("\x1b[2m");}F void _normvideo(void){_esc("\x1b[0m");}F void _highvideo(void){_esc("\x1b[0;1m");}
F void _textcolor(int c){static const char T[]="04261537";char b[12];sprintf(b,"\x1b[%c%cm",c&8?'9':'3',T[c&7]);_esc(b);}F int _kpr(void){_flo();return I_GetStt(0,SS_Ready,0)>0;}F void _delay(int n){_flo();F_Sleep(n);}
