// 準備運動: ブラウザーは、新しい関数をまず簡単な翻訳で動かし、よく使うと分かってから最適化する。
// ところが 1 回だけ呼ばれて長く回る関数は、簡単な翻訳のまま最後まで走ってしまう。
// そこで、ループを持つ関数の入口に「準備中なら、空回りしてすぐ戻る」を足し、それを順に呼ぶ関数 __n9warm を作る。
// 本番の前に __n9warm を呼ぶと、最適化が先に始まる。計算の結果は変わらない
#include "os9.h"
#define FAT 16                          // 空回りの中の、決して実行されない重い命令の数 (V8 は戻る距離を機械語の長さで数える)
#define SPIN 20000
typedef struct{u8*p;u32 n,cap;}Buf;
static void need(Buf*b,u32 k){if(b->n+k>b->cap){b->cap=(b->n+k)*3/2+256;b->p=realloc(b->p,b->cap);}}
static void put(Buf*b,const void*s,u32 k){need(b,k);memcpy(b->p+b->n,s,k);b->n+=k;}
static void b1(Buf*b,int c){need(b,1);b->p[b->n++]=c;}
static void lb(Buf*b,u32 v){do{int c=v&127;v>>=7;b1(b,v?c|128:c);}while(v);}
static void sl(Buf*b,int v){for(;;){int c=v&127;v>>=7;if((!v&&!(c&64))||(v==-1&&(c&64))){b1(b,c);return;}b1(b,c|128);}}
static u32 rd(const u8**p){u32 r=0,h=0,c;do{c=*(*p)++;if(h<32)r|=(c&127)<<h;h+=7;}while(c&128);return r;}
#define SK() while(*(p)++&128){}
static void memarg(const u8**q){const u8*p=*q;u32 a=rd(&p);if(a&64)SK();SK();*q=p;}
// 関数の中身を読む → 1: ループがあり、間接呼び出しがない  0: それ以外  -1: 知らない命令
static int scan(const u8*p,const u8*e){int loop=0,ind=0;while(p<e){int o=*p++;if(o>=0x45&&o<=0xc4)continue;if(o>=0x28&&o<=0x3e){memarg(&p);continue;}if(o>=0x20&&o<=0x26){SK();continue;}switch(o){case 3:loop=1;case 2:case 4:case 6:SK();break;case 0:case 1:case 5:case 0xb:case 0xf:case 0x1a:case 0x1b:case 0x19:case 0xa:case 0xd1:break;case 7:case 8:case 9:case 0xc:case 0xd:case 0x10:case 0x12:case 0x18:case 0x3f:case 0x40:case 0x41:case 0x42:case 0xd0:case 0xd2:SK();break;case 0x11:case 0x13:ind=1;SK();SK();break;case 0x14:case 0x15:ind=1;SK();break;case 0xe:{u32 n=rd(&p)+1;while(n--)SK();break;}case 0x1c:{u32 n=rd(&p);while(n--)SK();break;}case 0x1f:{SK();u32 n=rd(&p);while(n--){int k=*p++;if(k<2)SK();SK();}break;}case 0x43:p+=4;break;case 0x44:p+=8;break;
case 0xfc:{u32 s=rd(&p);if(s<8)break;if(s==8||s==10||s==12||s==14){SK();SK();}else if(s<18){SK();}else return-1;break;}
case 0xfd:{u32 s=rd(&p);if(s<12||s==92||s==93)memarg(&p);else if(s==12||s==13)p+=16;else if(s>=21&&s<=34)p++;else if(s>=84&&s<=91){memarg(&p);p++;}break;}case 0xfe:{u32 s=rd(&p);if(s==3)p++;else memarg(&p);break;}default:return-1;}}return p==e?loop&&!ind:-1;}
static void zero(Buf*b,int t){switch(t){case 0x7f:b1(b,0x41);b1(b,0);break;case 0x7e:b1(b,0x42);b1(b,0);break;case 0x7d:b1(b,0x43);put(b,"\0\0\0\0",4);break;case 0x7c:b1(b,0x44);put(b,"\0\0\0\0\0\0\0\0",8);break;case 0x7b:b1(b,0xfd);b1(b,12);put(b,"\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0",16);break;default:b1(b,0xd0);b1(b,t);}}
static void sect(Buf*o,int id,Buf*b){b1(o,id);lb(o,b->n);put(o,b->p,b->n);}
// 出力は大きさ。仕込むものがなければ 0
u32 n9warm(const u8*w,u32 n,u8**out){const u8*S[16]={0},*E[16]={0};int ord[64],no=0;const u8*p=w+8,*e=w+n;struct{int id;const u8*a,*b;}all[64];
while(p<e){int id=*p++;u32 l=rd(&p);if(no==64||id>13)return 0;all[no].id=id;all[no].a=p;all[no++].b=p+l;if(id){S[id]=p;E[id]=p+l;}p+=l;}if(!S[1]||!S[3]||!S[7]||!S[10])return 0;(void)ord;
// 型
p=S[1];u32 nt=rd(&p);const u8**T=calloc(nt,4);for(u32 i=0;i<nt;i++){if(*p!=0x60)return 0;T[i]=++p;u32 k=rd(&p);p+=k;k=rd(&p);p+=k;}
u32 fi=0,gi=0;if(S[2]){p=S[2];u32 k=rd(&p);while(k--){u32 l=rd(&p);p+=l;l=rd(&p);p+=l;int t=*p++;if(t==0){fi++;SK();}else if(t==1){p++;u32 f=rd(&p);SK();if(f&1)SK();}else if(t==2){u32 f=rd(&p);SK();if(f&1)SK();}else if(t==3){gi++;p+=2;}else{p++;SK();}}}
// 目印 __n9end より前が利用者の関数
p=S[7];u32 end=0,ne=rd(&p);const u8*ex0=p;for(u32 i=0;i<ne;i++){u32 l=rd(&p);int hit=l==7&&!memcmp(p,"__n9end",7);if(l==8&&!memcmp(p,"__n9warm",8))return 0;p+=l;int k=*p++;u32 x=rd(&p);if(hit&&!k)end=x;}if(!end)return 0;
p=S[3];u32 nf=rd(&p);u32*ft=malloc(nf*4);const u8*fn0=p;for(u32 i=0;i<nf;i++)ft[i]=rd(&p);
u32 ng=0;const u8*g0=0;if(S[6]){p=S[6];ng=rd(&p);g0=p;}u32 G=gi+ng,hits=0,bytes=0;
Buf code={0},call={0};b1(&call,0);b1(&call,0x41);b1(&call,1);b1(&call,0x24);lb(&call,G);p=S[10];rd(&p);
for(u32 i=0;i<nf;i++){const u8*s=p;u32 l=rd(&p);const u8*b=p,*z=p+l;p=z;int ok=0;const u8*q=b;u32 nl=0,ng2=0;const u8*lv=0;if(fi+i<end&&hits<128){ng2=rd(&q);lv=q;for(u32 k=0;k<ng2;k++){nl+=rd(&q);q++;}ok=scan(q,z);if(ok<0)ok=0;}
if(!ok){put(&code,s,z-s);continue;}hits++;bytes+=l;const u8*t=T[ft[i]];u32 np=rd(&t);const u8*pt=t;t+=np;u32 nr=rd(&t);
Buf f={0};lb(&f,ng2+1);put(&f,lv,q-lv);b1(&f,1);b1(&f,0x7f);b1(&f,0x23);lb(&f,G);b1(&f,4);b1(&f,0x40);b1(&f,0x41);sl(&f,SPIN);b1(&f,0x21);lb(&f,np+nl);b1(&f,3);b1(&f,0x40);b1(&f,0x23);lb(&f,G);b1(&f,0x45);b1(&f,4);b1(&f,0x40);for(int k=0;k<FAT;k++)put(&f,"\x41\0\x41\0\x41\0\xfc\x0b\0",9);b1(&f,0xb);b1(&f,0x20);lb(&f,np+nl);b1(&f,0x41);b1(&f,1);b1(&f,0x6b);b1(&f,0x22);lb(&f,np+nl);b1(&f,0xd);b1(&f,0);b1(&f,0xb);for(u32 k=0;k<nr;k++)zero(&f,t[k]);b1(&f,0xf);b1(&f,0xb);put(&f,q,z-q);lb(&code,f.n);put(&code,f.p,f.n);free(f.p);
for(u32 k=0;k<np;k++)zero(&call,pt[k]);b1(&call,0x10);lb(&call,fi+i);for(u32 k=0;k<nr;k++)b1(&call,0x1a);}
if(!hits)return 0;b1(&call,0x41);b1(&call,0);b1(&call,0x24);lb(&call,G);b1(&call,0x41);sl(&call,bytes);b1(&call,0xb);lb(&code,call.n);put(&code,call.p,call.n);
Buf o={0};put(&o,w,8);int gd=0;for(int i=0;i<no;i++){int id=all[i].id;Buf b={0};if((id>=7&&id<=12)&&!gd&&!S[6]){gd=1;lb(&b,1);put(&b,"\x7f\x01\x41\0\x0b",5);sect(&o,6,&b);b.n=0;}
switch(id){case 0:{const u8*q=all[i].a;u32 l=rd(&q);if((l==4&&!memcmp(q,"name",4))||(l>9&&!memcmp(q,"metadata.",9)))break;}default:put(&b,all[i].a,all[i].b-all[i].a);sect(&o,id,&b);break;case 1:p=S[1];rd(&p);lb(&b,nt+1);put(&b,p,E[1]-p);put(&b,"\x60\0\1\x7f",4);sect(&o,1,&b);break;case 3:lb(&b,nf+1);put(&b,fn0,E[3]-fn0);lb(&b,nt);sect(&o,3,&b);break;case 6:gd=1;lb(&b,ng+1);put(&b,g0,E[6]-g0);put(&b,"\x7f\x01\x41\0\x0b",5);sect(&o,6,&b);break;case 7:lb(&b,ne+1);put(&b,ex0,E[7]-ex0);b1(&b,8);put(&b,"__n9warm",8);b1(&b,0);lb(&b,fi+nf);sect(&o,7,&b);break;case 10:lb(&b,nf+1);put(&b,code.p,code.n);sect(&o,10,&b);break;}free(b.p);}
free(code.p);free(call.p);free(ft);free(T);*out=o.p;return o.n;}
