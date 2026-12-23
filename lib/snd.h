// snd: 音。中身は /h0/CMDS/snd (副プログラムのモジュール) で、初めて使うときに F$Link でつながる
#ifndef SND_H
#define SND_H
#include <os9.h>
enum{W_SQUARE,W_TRIANGLE,W_SAW,W_SINE,W_NOISE,W_PULSE};
#define SND_LIST(X) \
X(void,   wave, (int ch,int w),(ch,w)) X(void,vol,(int ch,double v),(ch,v))   /* チャンネル (0-7) の音色と大きさ (0-1) */ \
X(void,   tone, (int ch,double hz,double ms),(ch,hz,ms))                      /* 今すぐ鳴らす (待たない) */ \
X(int,    play, (const char*mml),(mml))                                       /* 楽譜。"T120 L8 CDEFG" など、, で次のチャンネル。前の続きに並ぶ */ \
X(void,   pcm,  (const float*s,int n,double rate),(s,n,rate))                 /* 波形 (-1 から 1)。前の続きに並ぶ */ \
X(double, left, (void),()) X(void,wait,(void),()) X(void,stop,(void),())      /* 残りのミリ秒、終わるまで待つ、止める */
#define SND_F(r,n,a,c) r(*n)a;
typedef struct{SND_LIST(SND_F)}SndApi;
#ifndef SND_IMPL
#ifdef __cplusplus
extern "C" {
#endif
__attribute__((weak)) const SndApi*_sndp;
__attribute__((weak,noinline,cold)) void _sndld(void){int m=F_Link("snd");if(m<0)die(m,"snd");int e=F_Entry(m,"api");if(e<0)die(e,"snd");_sndp=((const SndApi*(*)(void))e)();}
#define SND_W(r,n,a,c) static inline r snd_##n a{if(__builtin_expect(!_sndp,0))_sndld();return _sndp->n c;}
SND_LIST(SND_W)
#ifdef __cplusplus
}
#endif
#endif
#endif
