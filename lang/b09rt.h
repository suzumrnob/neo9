// BASIC09 の実行時の部品。コンパイラーが作る C の先頭に取り込まれる。文字列は FFH で終わる (いっぱいなら終わりの印なし)
#include <os9.h>
#include <setjmp.h>
#define F static
typedef struct _frm{jmp_buf*eh;char*sb;struct _big*bg;}_Frm;
typedef struct _big{struct _big*nx;}_Big;
static int _pi=-1;static const char*const _pnm[];static jmp_buf*_eh;
static int _eno,_oc,_op,_opn=1,_im,_iend,_dga,_dvi,_dvt;static double _dvr,_rndv;static char*_dvs,*_ip;
#define SSZ 1048576
static char _ss[SSZ],*_ssp=_ss,_ob[8192],_ib[4100];
__attribute__((noinline,cold)) F void _err(int n);
// ----- 出力 -----
F void _bf(void){char*p=_ob;while(_op>0){int n=I_Write(_opn,p,_op);if(n<=0){_op=0;_err(-n);}p+=n;_op-=n;}_op=0;}
F void _flu(void){if(_op)_bf();}
#ifdef B9SUB      // 部品 (-sub): 呼んだ側へ戻るときに、たまった字を出す
#define _fin() do{if(_pi<0)_flu();}while(0)
#else
#define _fin()
#endif
F void _pp(int n){if(n!=_opn){_flu();_opn=n;_oc=0;}}
F void _p1(void){_pp(1);}
F int _tty(void){static int t=-1;if(t<0){Opt o;t=I_GetStt(1,SS_Opt,&o)>=0&&o.type==3;}return t;}
F inline void _pc(int c){if(_op>=8190)_bf();_ob[_op++]=c;_oc+=(c&0xc0)!=0x80;}
F void _pn(void){_oc=0;_ob[_op++]=10;if(_opn!=1||_tty()||_op>=8000)_bf();}
F void _pst(const char*s){while(*s)_pc(*s++);}
F void _pS(const char*s){while(*s!=-1)_pc(*s++);}
F void _plit(const char*s){_pp(1);_pS(s);_pn();}
F void _itoa(int n,char*b){u32 u=n;char t[12];int i=0;if(n<0){*b++='-';u=-u;}do t[i++]=u%10+'0';while(u/=10);while(i)*b++=t[--i];*b=0;}
F void _pI(int n){char b[14];_itoa(n,b);_pst(b);}
F void _pL(int n){_pst(n?"True":"False");}
#define DG 15
F void _rtoa(double v,char*b){char d[40];int e,n,i;if(v<0){*b++='-';v=-v;}if(v==0){strcpy(b,"0.");return;}if(v!=v||v>1.7e308){strcpy(b,v!=v?"NaN":"Infinity");return;}snprintf(d,40,"%.*e",DG-1,v);e=atoi(strchr(d,'e')+1);for(i=1;i<DG;i++)d[i]=d[i+1];n=DG;while(n>1&&d[n-1]=='0')n--;
if(e>=0&&e<DG){for(i=0;i<=e;i++)*b++=i<n?d[i]:'0';*b++='.';for(;i<n;i++)*b++=d[i];}else if(e<0&&n-e<=DG+2){*b++='.';for(i=-1;i>e;i--)*b++='0';for(i=0;i<n;i++)*b++=d[i];}else{*b++=d[0];*b++='.';for(i=1;i<n;i++)*b++=d[i];*b++='E';*b++=e<0?'-':'+';if(e<0)e=-e;if(e>99)*b++=e/100+'0';*b++=e/10%10+'0';*b++=e%10+'0';}*b=0;}
F void _pR(double v){char b[40];_rtoa(v,b);_pst(b);}
F void _pz(void){do _pc(' ');while(_oc&15);}
F void _pt(int n){if(n<1||n>4000)_err(67);while(_oc<n-1)_pc(' ');}
F void _pw(void){_pc(0);}
// ----- エラー -----
F const char*_emt(int n,int ja){static const struct{short n;const char*s,*j;}T[]={{14,"Bad path","そのパスは開いていません。OPEN か CREATE を先に実行してください"},{16,"Bad number","数として読めない文字です"},{32,"Memory full","メモリーが足りません"},{43,"Unknown procedure","その名前の手続きはありません。つづりを確かめてください"},{45,"Divide by zero","0 で割りました。割る数が 0 にならないか確かめてください"},{46,"Type mismatch","型が合いません。数と文字列を取り違えていないか確かめてください"},{47,"String stack overflow","文字列が長すぎます"},{50,"Floating overflow","数が大きすぎて表せません"},{52,"Value out of range","その型に入らない大きさの数です"},{53,"Subroutine stack overflow","GOSUB が深くなりすぎました\n  RETURN を通らずに、くり返していないか確かめてください"},{54,"RETURN without GOSUB","GOSUB していないのに RETURN に来ました\n  手前に END が要らないか確かめてください"},{55,"Subscript out of range","配列の範囲の外です。添字と DIM の大きさを確かめてください"},{56,"Parameter error","渡す値の数か型が、相手の PARAM と合いません"},{58,"I/O type mismatch","読み書きする型が合いません"},{59,"Bad numeric input","数を入れるところに、数でないものが入りました"},{61,"Bad input format","入力の形が合いません"},{62,"USING repeat error","USING の書き方で、くり返しの形が正しくありません"},{63,"USING syntax error","USING の書き方が正しくありません"},{67,"Illegal argument","関数に渡した値が、使える範囲の外です"},{78,"Seek out of range","ファイルの範囲の外へ SEEK しました"},{79,"No DATA","READ で読む DATA が、もうありません\n  DATA の数を確かめるか、RESTORE で戻してください"}};for(u32 i=0;i<sizeof T/sizeof*T;i++)if(T[i].n==n)return ja?T[i].j:T[i].s;return ja?"":errmsg(n);}
F void _err(int n){if(n<0)n=-n;_eno=n;int o=_op;_op=0;if(_opn==1&&o)I_Write(1,_ob,o);if(_eh){_oc=0;_opn=1;longjmp(*_eh,1);}fprintf(stderr,"%sERROR #%03d - %s\nin %s\n",_oc&&_opn==1?"\n":"",n,_emt(n,0),_pi>=0?_pnm[_pi]:"?");if(*_emt(n,1))fprintf(stderr,"  %s\n",_emt(n,1));F_Exit(n|0x100);}
F int _ERR(void){int n=_eno;_eno=0;return n;}
F void _stopa(void){_flu();F_Exit(0);}
F int _rdln(int p,char*b,int n){int r=I_ReadLn(p,b,n);if(r==-E_EOF)r=0;return r;}
F void _paus(void){_flu();fprintf(stderr,"BREAK: %s  (Enter)",_pnm[_pi]);char b[300];_rdln(0,b,300);}
// ----- 文字列 -----
F inline char*_sl(int n){char*r=_ssp;if(r+n+1>_ss+SSZ)_err(47);_ssp=r+n+1;return r;}
F inline int _sn(const char*p,int m){const char*q=memchr(p,-1,m);return q?q-p:m;}
F char*_sv(const char*p,int m){int n=_sn(p,m);char*r=_sl(n);memcpy(r,p,n);r[n]=-1;return r;}
F inline int _slen(const char*s){const char*p=s;while(*p!=-1)p++;return p-s;}
F void _sas(char*p,int m,const char*s){int n=_slen(s);if(n>m)n=m;memmove(p,s,n);if(n<m)p[n]=-1;}
F char*_scat(const char*a,const char*b){int x=_slen(a),y=_slen(b);char*r=_sl(x+y);memcpy(r,a,x);memcpy(r+x,b,y);r[x+y]=-1;return r;}
F int _scmp(const char*a,const char*b){while(*a==*b){if(*a==-1)return 0;a++;b++;}if(*a==-1)return-1;if(*b==-1)return 1;return(u8)*a<(u8)*b?-1:1;}
F char*_smid(const char*s,int a,int n){int l=_slen(s);if(a<1)a=1;if(a-1>=l||n<=0)n=0,a=1;else if(n>l-a+1)n=l-a+1;char*r=_sl(n);memcpy(r,s+a-1,n);r[n]=-1;return r;}
F char*_slft(const char*s,int n){return _smid(s,1,n);}
F char*_srgt(char*s,int n){int l=_slen(s);if(n<0)n=0;return n>=l?s:s+(l-n);}
F char*_strm(const char*s){int n=_slen(s);while(n&&s[n-1]==' ')n--;char*r=_sl(n);memcpy(r,s,n);r[n]=-1;return r;}
F char*_schr(int n){char*r=_sl(1);r[0]=n;r[1]=-1;return r;}
F char*_szs(const char*b){int n=strlen(b);char*r=_sl(n);memcpy(r,b,n);r[n]=-1;return r;}
F char*_sstI(int n){char b[14];_itoa(n,b);return _szs(b);}
F char*_sstR(double v){char b[40];_rtoa(v,b);return _szs(b);}
F int _sasc(const char*s){if(*s==-1)_err(67);return*s&255;}
F int _ssub(const char*a,const char*b){for(const char*s=b;*s!=-1;s++){const char*p=a,*q=s;while(*p!=-1&&*p==*q)p++,q++;if(*p==-1)return s-b+1;}return 0;}
F char*_date(void){Tm t;char b[40];timeof(F_Time(),&t);snprintf(b,40,"%02d/%02d/%02d %02d:%02d:%02d",t.y%100,t.mo,t.d,t.h,t.mi,t.s);return _szs(b);}
F const char*_nump;
F int _isn(const char*s,char*b){char*p=b,*e=b+60;int d=0;while(*s==' ')s++;if(*s=='$'){u32 v=0;s++;while((*s>='0'&&*s<='9')||((*s&0xdf)>='A'&&(*s&0xdf)<='F')){v=v*16+(*s<='9'?*s-'0':(*s&0xdf)-55);s++;d=1;}_dvi=v;_nump=s;return d?2:0;}
#define PUT if(p<e)*p++=*s;s++
if(*s=='-'||*s=='+'){PUT;}while(*s>='0'&&*s<='9'){PUT;d=1;}if(*s=='.'){PUT;while(*s>='0'&&*s<='9'){PUT;d=1;}}if(d&&(*s=='E'||*s=='e')){PUT;if(*s=='-'||*s=='+'){PUT;}while(*s>='0'&&*s<='9'){PUT;}}*p=0;_nump=s;return d;}
F double _sval(const char*s){char b[64];int k=_isn(s,b);while(*_nump==' ')_nump++;if(!k||*_nump!=-1)_err(16);return k==2?(double)_dvi:atof(b);}
// ----- 数 -----
F inline int _fix(double v){v=v<0?v-.5:v+.5;if(!(v<2147483648.&&v>-2147483649.))_err(52);return(int)v;}
F inline int _byt(int n){if(n<-128||n>255)_err(52);return n;}
F inline int _idv(int a,int b){if(!b)_err(45);return b==-1?-a:a/b;}
F inline int _imo(int a,int b){if(!b)_err(45);return b==-1?0:a%b;}
F inline double _rdv(double a,double b){if(b==0)_err(45);return a/b;}
F inline double _int(double v){return __builtin_trunc(v);}
F inline double _rmo(double a,double b){if(b==0)_err(45);return a-b*_int(a/b);}
F inline int _sgR(double v){return v<0?-1:v>0;}
F double _pwr(double a,double b){if(a<0&&b!=_int(b))_err(67);if(a==0){if(b<0)_err(45);return b==0;}return pow(a,b);}
F inline double _sqt(double v){if(v<0)_err(67);return sqrt(v);}
F double _lg(double v){if(v<=0)_err(67);return log(v);}
#define DR 0.017453292519943295
F double _sin(double v){return sin(_dga?v*DR:v);}F double _cos(double v){return cos(_dga?v*DR:v);}F double _tan(double v){return tan(_dga?v*DR:v);}F double _ang(double v){return _dga?v/DR:v;}
F double _atn(double v){return _ang(atan(v));}F double _asn(double v){if(v<-1||v>1)_err(67);return _ang(asin(v));}F double _acs(double v){if(v<-1||v>1)_err(67);return _ang(acos(v));}
F u64 _rs=0x9e3779b97f4a7c15ull;F double _rnd(double v){static int on;if(!on){on=1;_rs^=(u64)(F_Time()*1000)*0x2545f4914f6cdd1dull;}if(v<0){_rs=(u64)(-v*65537)*0x9e3779b97f4a7c15ull|1;v=0;}_rs^=_rs<<13;_rs^=_rs>>7;_rs^=_rs<<17;double r=(double)(_rs>>11)/9007199254740992.;return v==0?r:r*v;}
F inline int _ix(int i,int n){if((u32)i>=(u32)n)_err(55);return i;}
// ----- 入力 -----
F int _bad(void){if(_im==2)_err(46);if(_im)_err(58);fputs("** INPUT ERROR - RETYPE **\n",stderr);return 0;}
F void _get1(int n){int k=_rdln(n,_ib,4096);if(k==-E_Signal)F_Exit(0x203);if(k<0)_err(-k);if(!k)_err(211);if(_ib[k-1]==10)k--;_ib[k]=-1;_ip=_ib;_iend=0;}
F void _inp(int n,const char*s){int k=n;if(_op)k=_opn;_flu();if(n<0){n=0;k=1;}if(s)I_Write(k,s,_slen(s));else I_Write(k,"? ",2);_oc=0;_get1(n);_im=0;}
F void _rdl(int n){_flu();_get1(n);_im=1;}
F int _sep(void){while(*_ip==' ')_ip++;if(*_ip==','||*_ip==0)_ip++;else if(*_ip!=-1&&!_im)return 0;return 1;}
F int _numi(void){char b[64];if(*_ip==-1)return 0;int k=_isn(_ip,b);if(!k)return 0;_dvr=k==2?(double)_dvi:atof(b);_ip=(char*)_nump;return _sep();}
F int _iR(double*p){if(!_numi())return _bad();*p=_dvr;return 1;}
F int _iI(int*p){if(!_numi()||_dvr>2147483647.||_dvr<-2147483648.)return _bad();*p=_fix(_dvr);return 1;}
F int _iB(u8*p){if(!_numi()||_dvr>255||_dvr<0)return _bad();*p=_fix(_dvr);return 1;}
F int _iS(char*p,int n){if(_iend)return _bad();if(!_im)while(*_ip==' ')_ip++;while(*_ip!=-1&&*_ip!=0&&(_im||*_ip!=',')){if(n>0)*p++=*_ip,n--;_ip++;}if(n>0)*p=-1;if(*_ip!=-1)_ip++;else _iend=1;return 1;}
F int _iL(char*p){while(*_ip==' ')_ip++;char c=*_ip&0xdf;if(c!='T'&&c!='F')return _bad();*p=c=='T'?-1:0;while(*_ip!=-1&&*_ip!=','&&*_ip)_ip++;return _sep();}
// ----- ファイル -----
F char*_zs(const char*s){char*r=_sv(s,1<<30);r[_slen(r)]=0;return r;}
F void _ck(int n){if(n<0)_err(-n);}
F int _open(const char*s,int m,int cr){_flu();int p=cr?I_Create(_zs(s),m,m&4?0x3f:0x0b):I_Open(_zs(s),m);_ck(p);return p;}
F void _clos(int p){_flu();_ck(I_Close(p));}
F void _sk(int p,double v){if(v<0)_err(78);_flu();double r=I_Seek(p,v,0);if(r<0)_err((int)-r);}
F void _get(int p,char*a,int n){_flu();int k=I_Read(p,a,n);if(k==-E_EOF||!k)_err(211);_ck(k);}
F void _put(int p,const char*a,int n){_flu();_ck(I_Write(p,a,n));}
F int _eof(int p){return I_GetStt(p,SS_EOF,0)>0;}
F int _shp(const char*s,char**o){char*z=_zs(s);int n=strlen(z);char*b=_sl(n+8);sprintf(b,"-c \"%s\"",z);for(char*p=b+4;p<b+4+n;p++)if(*p=='"')*p=1;*o=b;return n+5;}
F void _shl(const char*s){_flu();_oc=0;char*b;int n=_shp(s,&b),st=0;if(*s==-1)b="",n=0;int r=F_Fork("shell",b,n,0);_ck(r);I_SetStt(2,SS_Fg,r);for(;;){int q=F_Wait(&st);if(q==r||(q<0&&q!=-E_Signal))break;}if(st&255)_err(st&255);}
F void _chn(const char*s){_flu();char*b;int n=_shp(s,&b);_ck(F_Chain("shell",b,n,0));}
// ----- PRINT USING -----
F char*_uf,*_up,*_ugp[6];F int _ug[6],_ud,_urp,_uw,_uq,_uj,_uu;
F void _uset(const char*s){_uf=_up=_sv(s,1<<30);_ud=0;_urp=0;}
F int _unum(void){int n=0;while(*_up>='0'&&*_up<='9')n=n*10+*_up++-'0';return n;}
F int _unx(int last){int w=0;for(;;){if(_urp>0){_urp--;return _uu;}int c=*_up;if(c==-1){if(last)return 0;if(w++)_err(63);_up=_uf;_ud=0;continue;}if(c==','||c==' '){_up++;continue;}if(c==')'){if(!_ud)_err(63);_up++;if(--_ug[_ud-1]>0)_up=_ugp[_ud-1];else _ud--;continue;}int n=_unum();c=*_up++;if(c=='('){if(_ud>=6)_err(62);_ug[_ud]=n?n:1;_ugp[_ud++]=_up;continue;}if(n)_err(63);if(c=='\''||c=='"'){while(*_up!=c){if(*_up==-1)_err(63);_pc(*_up++);}_up++;continue;}if(c>='a')c-=32;if(c=='T'){_pt(_unum());continue;}if(c=='X'){n=_unum();while(n-->0)_pc(' ');continue;}if(c<=0||!strchr("REIHSB",c))_err(63);if(last){_up--;return 0;}_uw=_unum();_uq=0;if(*_up=='.')_up++,_uq=_unum();_uj='<';if(*_up=='<'||*_up=='>'||*_up=='^')_uj=*_up++;_uu=c;if(!_uw)_err(63);return c;}}
F void _uend(void){_unx(1);}
F void _uout(const char*b,int l){if(l>_uw){for(int i=0;i<_uw;i++)_pc('*');return;}int p=_uw-l;if(_uj=='>'){while(p-->0)_pc(' ');while(l--)_pc(*b++);}else{while(l--)_pc(*b++);while(p-->0)_pc(' ');}}
F void _uR(double v){char b[400],*p=b+1;snprintf(p,390,_uu=='E'?"%.*E":"%.*f",_uq,v);int l=strlen(p);if(_uj=='^'){if(*p=='-'){p++;p[l-1]='-';}else{p[l]=' ';l++;}p[l]=0;_uj='>';_uout(p,l);_uj='^';return;}if(_uj=='<'&&*p!='-'){*--p=' ';l++;}_uout(p,l);}
F void _uI(int n){char b[16],*p=b+1;_itoa(n,p);int l=strlen(p);if(_uj=='^'){int m=n<0;if(m)p++,l--;if(l+1>_uw){_uout(p,999);return;}_pc(m?'-':' ');for(m=_uw-1-l;m>0;m--)_pc('0');while(l--)_pc(*p++);return;}if(_uj=='<'&&*p!='-'){*--p=' ';l++;}_uout(p,l);}
F void _uS(const char*s,int l){if(l>_uw)l=_uw;if(_uj=='^'){int p=(_uw-l)/2;_uw-=p;while(p-->0)_pc(' ');_uj='<';_uout(s,l);_uj='^';}else _uout(s,l);}
F void _uH(const char*a,int n,int rev){char b[520];int l=0;for(int i=0;i<n&&i<256;i++)l+=sprintf(b+l,"%02X",a[rev?n-1-i:i]&255);char*q=b;if(l>_uw)q+=l-_uw,l=_uw;_uS(q,l);}
F void _yI(int n){switch(_unx(0)){case'I':_uI(n);break;case'R':case'E':_uR(n);break;case'H':_uH((char*)&n,4,1);break;default:_err(58);}}
F void _yR(double v){switch(_unx(0)){case'R':case'E':_uR(v);break;case'I':_uI(_fix(v));break;case'H':_uH((char*)&v,8,1);break;default:_err(58);}}
F void _yS(const char*s){switch(_unx(0)){case'S':_uS(s,_slen(s));break;case'H':_uH(s,_slen(s),0);break;default:_err(58);}}
F void _yL(int n){char b=n?-1:0;switch(_unx(0)){case'B':if(n)_uS("True",4);else _uS("False",5);break;case'H':_uH(&b,1,0);break;default:_err(58);}}
// ----- READ (DATA) -----
F double _gR(void){if(_dvt=='R')return _dvr;if(_dvt=='I')return _dvi;_err(46);return 0;}F int _gI(void){if(_dvt=='I')return _dvi;if(_dvt=='R')return _fix(_dvr);_err(46);return 0;}F char*_gS(void){if(_dvt!='S')_err(46);return _dvs;}F int _gL(void){if(_dvt!='L')_err(46);return _dvi;}
// ----- そのほか -----
F void _sinit(char*p,int n,int z){while(n-->0)*p=-1,p+=z;}
F void*_bg(_Frm*f,size_t n){_Big*b=calloc(1,n+16);if(!b)_err(32);b->nx=f->bg;f->bg=b;return(char*)b+16;}
F void _bgf(_Frm*f){while(f->bg){_Big*b=f->bg;f->bg=b->nx;free(b);}}
F int _same(const char*s,const char*n){while(*s!=-1&&*n&&toupper(*s)==toupper(*n))s++,n++;return*s==-1&&!*n;}
F void _ag(const char*s,int k,void*p,int n){char*r=_szs(s);_ip=r;_iend=0;_im=2;switch(k){case'R':_iR(p);break;case'I':_iI(p);break;case'B':_iB(p);break;case'L':_iL(p);break;case'S':_iS(p,n);}}
// ----- モジュールをつなぐ ----- RUN で呼んだ名前が作業場所にないとき
typedef struct{const char*nm;int fn;}_Xt;F _Xt _xt[64];F int _xn;typedef struct{char*p;int n;}_Ar;
// 戻り値は関数の番号。名前_v という入口があれば (引数の数が自由なモジュール。gfx など)、マイナスにして返す
F int _xlk(const char*z){for(int i=0;i<_xn;i++)if(!strcasecmp(_xt[i].nm,z))return _xt[i].fn;char b[64];int i=0;for(;z[i]&&i<63;i++)b[i]=tolower(z[i]);b[i]=0;int m=F_Link(b);if(m<0)_err(43);int e=F_Entry(m,b);if(e<0)e=F_Entry(m,z);if(e<0){strcat(b,"_v");e=-F_Entry(m,b);if(e>0)_err(43);if(_xn<64){_xt[_xn].nm=strdup(z);_xt[_xn++].fn=e;}return e;}if(e<0)_err(43);if(_xn<64){_xt[_xn].nm=strdup(z);_xt[_xn++].fn=e;}return e;}
