// snd: 音の副プログラム。使い方は DEFS/snd.h。音の並びを作って F$Snd で渡すと、ブラウザーが時刻どおりに鳴らす
#define SND_IMPL
#include "snd.h"
#define API(r,n,a) EXPORT(#n) r s_##n a
typedef struct{double at,ms,hz,vol,wave;}Note;                                // at は F$Tick の時刻
SYS("F$Snd") int F_Snd(const Note*n,int k);SYS("F$Pcm") int F_Pcm(const float*s,int n,double rate,double at);
#define NC 8
static struct{int wave;double vol,end;int oct,len,q,dot;}C[NC];static double tempo=120,pend;static int up;
static void init(void){if(up)return;up=1;for(int i=0;i<NC;i++)C[i].wave=0,C[i].vol=.5,C[i].oct=4,C[i].len=4,C[i].q=7;}
API(void,wave,(int c,int w)){init();if((u32)c<NC)C[c].wave=w;}API(void,vol,(int c,double v)){init();if((u32)c<NC)C[c].vol=v<0?0:v>1?1:v;}
API(void,tone,(int c,double hz,double ms)){init();if((u32)c>=NC)return;double t=F_Tick();Note n={t,ms,hz,C[c].vol,C[c].wave};if(t+ms>C[c].end)C[c].end=t+ms;F_Snd(&n,1);}
static int numb(const char**p,int d){int v=0,k=0;while(**p>='0'&&**p<='9')v=v*10+*(*p)++-'0',k=1;return k?v:d;}
// 楽譜: C D E F G A B と + # -、R 休み、数字は長さ (4 が四分音符)、. 付点、O4 < > オクターブ、L 長さの省略値、T 速さ、V 大きさ 0-15、@ 音色 0-5、Q 切る長さ 1-8、, 次のチャンネル
API(int,play,(const char*p)){init();static const signed char K[]={9,11,0,2,4,5,7};static Note N[256];int n=0,c=0;double now=F_Tick()+30,t0=now;for(int i=0;i<NC;i++)if(C[i].end>t0)t0=C[i].end;double t=t0;
  for(;;){int ch=*p;if(ch)p++;if(ch>='a'&&ch<='z')ch-=32;if(!ch||ch==','){C[c].end=t;if(!ch)break;if(++c>=NC)return-1;t=t0;continue;}
    if(ch==' '||ch==10||ch==13||ch=='|')continue;if(ch>='A'&&ch<='G'||ch=='R'){int k=ch=='R'?-99:K[ch-'A']+C[c].oct*12;while(*p=='+'||*p=='#'||*p=='-')k+=*p++=='-'?-1:1;int l=numb(&p,0);double d=240000/tempo/(l>0?l:C[c].len);if(!l&&C[c].dot)d*=1.5;double e=d;while(*p=='.')e/=2,d+=e,p++;
      if(k>=0){if(n==256)F_Snd(N,n),n=0;double hz=440*pow(2,(k-57)/12.);N[n++]=(Note){t,d*C[c].q/8,hz,C[c].vol,C[c].wave};}t+=d;}
    else if(ch=='O')C[c].oct=numb(&p,4);else if(ch=='>')C[c].oct++;else if(ch=='<')C[c].oct--;else if(ch=='L'){int l=numb(&p,4);C[c].len=l?l:4;C[c].dot=0;if(*p=='.')p++,C[c].dot=1;}else if(ch=='T'){int v=numb(&p,120);tempo=v<20?20:v;}else if(ch=='V'){int v=numb(&p,8);C[c].vol=(v>15?15:v)/15.;}else if(ch=='@')C[c].wave=numb(&p,0);else if(ch=='Q'){int q=numb(&p,7);C[c].q=q<1?1:q>8?8:q;}else return-1;}
  if(n)F_Snd(N,n);return 0;}
API(void,pcm,(const float*s,int n,double rate)){double t=F_Tick()+20;if(pend<t)pend=t;F_Pcm(s,n,rate,pend);pend+=n*1000./rate;}
API(double,left,(void)){double e=pend,t=F_Tick();for(int i=0;i<NC;i++)if(C[i].end>e)e=C[i].end;return e>t?e-t:0;}
API(void,wait,(void)){double l;while((l=s_left())>0)F_Sleep(l>200?200:l);}
API(void,stop,(void)){F_Snd(0,0);pend=0;for(int i=0;i<NC;i++)C[i].end=0;}
static SndApi A_;EXPORT("api") const SndApi*api(void){init();
#define SET(r,n,a,c) A_.n=s_##n;
  SND_LIST(SET) return&A_;}
typedef struct{char*p;int n;}Arg;
static double num(Arg*a){return a->n==8?*(double*)a->p:a->n==4?*(int*)a->p:*(u8*)a->p;}
static const char*zs(Arg*a){static char b[4100];int i=0;while(i<a->n&&i<4096&&(u8)a->p[i]!=255)b[i]=a->p[i],i++;b[i]=0;return b;}
static int eq(Arg*a,const char*s){int i=0;for(;i<a->n&&(u8)a->p[i]!=255;i++){int c=a->p[i];if(c>='A'&&c<='Z')c+=32;if(c!=s[i]||!s[i])return 0;}return!s[i];}
#define F(s,k,x) if(eq(a,s)){if(n!=k+1)return 56;x;return 0;}
EXPORT("snd_v") int snd_v(int n,Arg*a){if(n<1)return 56;F("play",1,if(s_play(zs(a+1))<0)return 67)F("tone",3,s_tone(num(a+1),num(a+2),num(a+3)))F("wave",2,s_wave(num(a+1),num(a+2)))F("vol",2,s_vol(num(a+1),num(a+2)))F("wait",0,s_wait())F("stop",0,s_stop())return 43;}
