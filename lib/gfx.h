// gfx: 窓と 2D の絵。中身は /h0/CMDS/gfx (副プログラムのモジュール) で、初めて使うときに F$Link でつながる。
// どの言語からも、同じモジュールを使う。座標は左上が 0,0 で、右と下が増える向き。色は 0xRRGGBB
#ifndef GFX_H
#define GFX_H
#include <os9.h>
typedef struct{int type,a,b,c;}GEvent;              // EV_KEY: a=キー番号 b=文字  EV_KEYUP: a  EV_CHAR: b=文字  EV_MOVE/DOWN/UP: a=x b=y c=ボタン  EV_WHEEL: c=向き
enum{EV_NONE,EV_KEY,EV_KEYUP,EV_CHAR,EV_MOVE,EV_DOWN,EV_UP,EV_WHEEL,EV_CLOSE};
enum{K_BS=8,K_TAB=9,K_ENTER=13,K_SHIFT=16,K_CTRL=17,K_ALT=18,K_ESC=27,K_SPACE=32,K_LEFT=37,K_UP=38,K_RIGHT=39,K_DOWN=40}; // 英字と数字のキーは 'A' '1' など
enum{F_NORMAL=0,F_BOLD=1,F_ITALIC=2,F_MONO=4};
// 関数を足すときは、必ずこの表の最後に (前に作ったプログラムが、並びの順で呼ぶため)
//      戻り値        名前     引数                                                    説明
#define GFX_LIST(X) \
X(int,          open,    (const char*title,int w,int h),(title,w,h))               /* 窓を開く (1 つのプロセスに 1 つ) */ \
X(void,         close,   (void),())                                                /* 窓を閉じる。閉じずに終わると、絵が残る */ \
X(void,         show,    (void),())                                                /* 描いた絵を出し、次のコマまで待つ (1 秒に 60 回)。使わなければ描いたそばから出る */ \
X(void,         flip,    (void),())                                                /* 描いた絵を出す (待たない) */ \
X(void,         fps,     (double n),(n))                                           /* show の速さ。0 なら画面のコマごと */ \
X(int,          width,   (void),()) X(int,height,(void),())                        /* 描く先の大きさ */ \
X(void,         clear,   (int c),(c))                                              /* 全体を塗る */ \
X(void,         color,   (int c),(c)) X(void,alpha,(int a),(a))                    /* 色、濃さ (0 透明 ... 255) */ \
X(void,         pen,     (double w),(w))                                           /* 線の太さ */ \
X(void,         smooth,  (int on),(on))                                            /* 0 でギザギザのまま (速い) */ \
X(void,         clip,    (int x,int y,int w,int h),(x,y,w,h))                      /* 描ける範囲。w が 0 なら全体 */ \
X(void,         pset,    (double x,double y),(x,y)) X(int,pget,(int x,int y),(x,y)) \
X(void,         line,    (double x1,double y1,double x2,double y2),(x1,y1,x2,y2)) \
X(void,         box,     (double x,double y,double w,double h),(x,y,w,h))          /* 四角の枠 */ \
X(void,         bar,     (double x,double y,double w,double h),(x,y,w,h))          /* 塗った四角 */ \
X(void,         round,   (double x,double y,double w,double h,double r),(x,y,w,h,r)) /* 角の丸い、塗った四角 */ \
X(void,         grad,    (double x,double y,double w,double h,int c1,int c2),(x,y,w,h,c1,c2)) /* 上から下へ色が変わる四角 */ \
X(void,         circle,  (double x,double y,double r),(x,y,r)) X(void,disc,(double x,double y,double r),(x,y,r)) /* 円の枠、塗った円 */ \
X(void,         ellipse, (double x,double y,double rx,double ry),(x,y,rx,ry))      /* 塗った楕円 */ \
X(void,         arc,     (double x,double y,double r,double a,double b),(x,y,r,a,b)) X(void,pie,(double x,double y,double r,double a,double b),(x,y,r,a,b)) /* 弧、扇。角度は度、右が 0 で時計回り */ \
X(void,         tri,     (double x1,double y1,double x2,double y2,double x3,double y3),(x1,y1,x2,y2,x3,y3)) \
X(void,         poly,    (const double*xy,int n),(xy,n)) X(void,polyline,(const double*xy,int n),(xy,n)) /* xy は x,y,x,y... n は点の数 */ \
X(void,         fill,    (int x,int y),(x,y))                                      /* つながった同じ色を塗る */ \
X(void,         font,    (double size,int style),(size,style))                     /* 文字の大きさと F_BOLD など */ \
X(void,         text,    (double x,double y,const char*s),(x,y,s)) X(double,textw,(const char*s),(s)) /* 文字 (左上の位置)、その幅 */ \
X(int,          image,   (int w,int h),(w,h)) X(int,load,(const char*path),(path)) X(void,drop,(int img),(img)) /* 絵を作る、PNG や JPEG を読む、捨てる */ \
X(int,          imgw,    (int img),(img)) X(int,imgh,(int img),(img)) \
X(void,         target,  (int img),(img))                                          /* 描く先を絵にする。0 で窓に戻す */ \
X(void,         draw,    (int img,double x,double y),(img,x,y)) X(void,sprite,(int img,double x,double y,double scale,double angle),(img,x,y,scale,angle)) /* 絵を置く。sprite は中心の位置、倍率、回転 (度) */ \
X(unsigned*,    pixels,  (void),())                                                /* 描く先のメモリー。1 点 4 バイトで R,G,B,A の順、横に width() 個ずつ */ \
X(int,          rgb,     (int r,int g,int b),(r,g,b)) X(int,hsv,(double h,double s,double v),(h,s,v)) /* 色を作る。h は 0-360、s と v は 0-1 */ \
X(int,          mousex,  (void),()) X(int,mousey,(void),()) X(int,mouseb,(void),()) /* マウス。ボタンは 1 左 2 右 4 中 の和 */ \
X(int,          key,     (void),())                                                /* 打たれたキーを 1 つ。文字の番号、文字でないキーは 256+番号、なければ 0 */ \
X(int,          down,    (int k),(k))                                              /* そのキーが今押されているか */ \
X(int,          event,   (GEvent*e),(e)) X(int,wait,(GEvent*e),(e))                /* できごとを取り出す (なければ 0)、来るまで待つ */ \
X(void,         keepopen,(int on),(on))                                            /* 1 なら、× で終わらずに EV_CLOSE が届く */ \
X(double,       time,    (void),())                                                /* ミリ秒の時計 */ \
X(int,          gl,      (int samples),(samples))                                   /* この窓を OpenGL ES 3.0 (GLES3/gl3.h) で描く。samples は輪郭のなめらかさ 0 2 4 8。2D の絵は 3D の上に重なる */ \
X(void*,        window,  (void),())                                                 /* この窓を WebGPU (webgpu/neo9.h の neo9_surface) で描くための番地 */ \
X(int,          overlay, (void),())                                                 /* open の代わり: 端末の上に、透けた絵を重ねる。clear(-1) で透明、show で出す。キーとマウスは端末へ素通し。端末がなければ負の数 */ \
X(double,       unit,    (void),())                                                 /* 重ねた絵で、画面の 1 点が絵の何点か (細かい画面では 1 より大きい) */
#define GFX_F(r,n,a,c) r(*n)a;
typedef struct{GFX_LIST(GFX_F)}GfxApi;
#ifndef GFX_IMPL
#ifdef __cplusplus
extern "C" {
#endif
__attribute__((weak)) const GfxApi*_gfxp;
__attribute__((weak,noinline,cold)) void _gfxld(void){int m=F_Link("gfx");if(m<0)die(m,"gfx");int e=F_Entry(m,"api");if(e<0)die(e,"gfx");_gfxp=((const GfxApi*(*)(void))e)();}
#define GFX_W(r,n,a,c) static inline r gfx_##n a{if(__builtin_expect(!_gfxp,0))_gfxld();return _gfxp->n c;}
GFX_LIST(GFX_W)
#ifdef __cplusplus
}
#endif
#endif
#endif
