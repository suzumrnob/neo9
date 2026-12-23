// g3: やさしい 3D。中身は /h0/CMDS/g3 (副プログラムのモジュール) で、GPU で描く。光、影、霧、つや、半透明、絵の貼り付けつき。
// 右が +x、上が +y、手前が +z。角度は度。形の場所は、どれも真ん中。窓・キー・マウス・2D の絵と文字は gfx のものがそのまま使える (2D は 3D の上に重なる)
#ifndef G3_H
#define G3_H
#include <gfx.h>
// 関数を足すときは、必ずこの表の最後に (前に作ったプログラムが、並びの順で呼ぶため)
//      戻り値        名前     引数                                                    説明
#define G3_LIST(X) \
X(int,          open,    (const char*title,int w,int h),(title,w,h))               /* 3D の窓を開く */ \
X(void,         show,    (void),())                                                /* 描いたものを出し、次のコマまで待つ。形は毎コマ描き直す。カメラや光は残る */ \
X(void,         camera,  (double x,double y,double z,double tx,double ty,double tz),(x,y,z,tx,ty,tz)) /* 目の場所と、見る所 */ \
X(void,         fov,     (double deg),(deg))                                       /* 見える角度 (はじめは 50) */ \
X(void,         sky,     (int top,int bottom),(top,bottom))                        /* 空の色 */ \
X(void,         sun,     (double x,double y,double z,int color),(x,y,z,color))     /* 太陽のある方向と色 */ \
X(void,         ambient, (int color),(color))                                      /* 影の中の明るさ */ \
X(void,         lamp,    (double x,double y,double z,int color,double reach),(x,y,z,color,reach)) /* 電球。毎コマ 8 個まで */ \
X(void,         fog,     (int color,double a,double b),(color,a,b))                /* 霧。a の距離から出て b で見えなくなる。b が 0 ならなし */ \
X(void,         shadow,  (int on),(on))                                            /* 影 (はじめは 1) */ \
X(void,         color,   (int c),(c)) X(void,alpha,(int a),(a))                    /* 色、濃さ (0 透明 ... 255) */ \
X(void,         shine,   (double v),(v)) X(void,glow,(double v),(v))               /* つや、自分で光る強さ (0 ... 1) */ \
X(void,         texture, (int img),(img)) X(void,tile,(double n),(n))              /* gfx_image や gfx_load の絵を貼る (0 でやめる、-番号で作り直す)、くり返す数 */ \
X(void,         push,    (void),()) X(void,pop,(void),()) X(void,home,(void),())   /* 向きと場所を覚える、戻す、はじめに戻す */ \
X(void,         move,    (double x,double y,double z),(x,y,z)) X(void,scale,(double x,double y,double z),(x,y,z)) /* ここから先をずらす、伸ばす */ \
X(void,         turn,    (double deg,double x,double y,double z),(deg,x,y,z))      /* x,y,z の軸で回す */ \
X(void,         box,     (double x,double y,double z,double w,double h,double d),(x,y,z,w,h,d)) \
X(void,         ball,    (double x,double y,double z,double r),(x,y,z,r)) \
X(void,         tube,    (double x,double y,double z,double r,double h),(x,y,z,r,h)) X(void,cone,(double x,double y,double z,double r,double h),(x,y,z,r,h)) /* 円柱、円すい (縦向き) */ \
X(void,         ring,    (double x,double y,double z,double r,double t),(x,y,z,r,t)) /* 輪 (寝かせた向き)。t は太さの半分 */ \
X(void,         floor,   (double x,double y,double z,double w,double d),(x,y,z,w,d)) /* 平らな床 */ \
X(void,         line,    (double x1,double y1,double z1,double x2,double y2,double z2,double t),(x1,y1,z1,x2,y2,z2,t)) /* 太さ t の線 */ \
X(int,          load,    (const char*name),(name))                                 /* .obj の形を読む。番号が返る */ \
X(int,          mesh,    (int id),(id))                                            /* 形を自分で作り始める (0 で新しく、番号で作り直し)。番号が返る */ \
X(int,          vert,    (double x,double y,double z,double u,double v),(x,y,z,u,v)) /* 頂点を足す。0 からの番号が返る */ \
X(void,         face,    (int a,int b,int c),(a,b,c))                              /* 頂点 3 つで面を張る */ \
X(void,         draw,    (int id),(id))                                            /* 形を描く */ \
X(double,       screenx, (double x,double y,double z),(x,y,z)) X(double,screeny,(double x,double y,double z),(x,y,z)) /* 3D の場所が画面のどこか (後ろなら -10000) */
#define G3_F(r,n,a,c) r(*n)a;
typedef struct{G3_LIST(G3_F)}G3Api;
#ifndef GFX_IMPL
#ifdef __cplusplus
extern "C" {
#endif
__attribute__((weak)) const G3Api*_g3p;
__attribute__((weak,noinline,cold)) void _g3ld(void){int m=F_Link("g3");if(m<0)die(m,"g3");int e=F_Entry(m,"api");if(e<0)die(e,"g3");_g3p=((const G3Api*(*)(void))e)();}
#define G3_W(r,n,a,c) static inline r g3_##n a{if(__builtin_expect(!_g3p,0))_g3ld();return _g3p->n c;}
G3_LIST(G3_W)
#ifdef __cplusplus
}
#endif
#endif
#endif
