// 窓と絵と音の試験: node test/gfx.test.mjs   (文字の形だけは、ブラウザーの書体の代わりに四角で試す)
import {boot,cmd,ready,sleep} from './h.mjs';
let ok=0,ng=0;const m=boot({cols:120,rows:60}),enc=new TextEncoder();const A=(n,v)=>{if(v)ok++;else{ng++;console.log('NG:',n);}};
const T=async(c,want,max=60000)=>{const r=await cmd(m,c,max);const p=want instanceof RegExp?want.test(r):r===want;if(p)ok++;else{ng++;console.log('NG:',c,'\n  want',String(want),'\n  got ',JSON.stringify(r.slice(-900)));}return r;};
const put=(n,s)=>m.put('/h0/USER/'+n,enc.encode(s));let win=null,ends=[],snd=[],paints=0;
m.ui={open(w){win=w;w.o=new Uint8Array(w.w*w.h*4);},paint(w){if(w.grab(w.o))paints++;},end(w,x){w.grab(w.o);ends.push(x);}};m.onmsg=x=>{if(x.t==='snd')snd.push(x);};const px=(x,y)=>{const i=(y*win.w+x)*4;return win.o[i]<<16|win.o[i+1]<<8|win.o[i+2];};
await ready(m);await T('chd /h0/USER','');
// 端末の上に重ねる絵: 大きさは端末と同じ、clear(-1) で透明、半分透けた所の色は薄まらない
put('ov.c',String.raw`#include <gfx.h>
int main(){if(gfx_overlay()<0){puts("なし");return 0;}printf("%d %d %g\n",gfx_width(),gfx_height(),gfx_unit());for(int i=0;i<6;i++){gfx_clear(-1);gfx_color(0xff8040);gfx_bar(10,10,20,20);gfx_alpha(128);gfx_bar(40,10,20,20);gfx_alpha(255);gfx_show();}gfx_close();return 0;}`);
await T('cc ov.c -o ov','');await T('ov','なし');m.ui.glass=()=>300|200<<16;m.ui.dpr=()=>1.25;await T('ov','375 250 1.25');
{const q=(x,y)=>[...win.o.subarray((y*win.w+x)*4,(y*win.w+x)*4+4)].join();const a=(n,v,w)=>{if(v===w)ok++;else{ng++;console.log('NG:',n,v,w);}};a('透明',q(0,0),'0,0,0,0');a('濃い所',q(15,15),'255,128,64,255');a('半分透けた所',q(45,15),'255,128,64,128');}
await T('fly snow -t 1','');{let k=0;for(let i=3;i<win.o.length;i+=4)k+=win.o[i]>0;ok+=win.w===375;}win=null;delete m.ui.glass;
put('a.c',String.raw`#include <gfx.h>
int n(int x0,int y0,int x1,int y1,int c){int k=0;for(int y=y0;y<y1;y++)for(int x=x0;x<x1;x++)k+=gfx_pget(x,y)==c;return k;}
int main(){gfx_open("試験",200,150);gfx_clear(0x102030);printf("%06x %d %d %d\n",gfx_pget(5,5),gfx_pget(-1,0),gfx_width(),gfx_height());
gfx_color(0xff8040);gfx_bar(10,10,20,5);printf("bar %d %06x %06x\n",n(0,0,200,150,0xff8040),gfx_pget(10,10),gfx_pget(30,10));gfx_bar(10.5,30,1,1);printf("aa %06x %06x\n",gfx_pget(10,30),gfx_pget(11,30));
gfx_clear(0);gfx_color(0xffffff);gfx_line(0,0,199,0);gfx_line(5,2,5,9);printf("line %d\n",n(0,0,200,150,0xffffff));gfx_clear(0);gfx_smooth(0);gfx_line(0,0,99,49);printf("bres %d\n",n(0,0,200,150,0xffffff));gfx_smooth(1);
gfx_clear(0);gfx_disc(100,75,30);double s=0;for(int y=0;y<150;y++)for(int x=0;x<200;x++)s+=gfx_pget(x,y)&255;printf("disc %d\n",fabs(s/255-2827.4)<8);gfx_clear(0);gfx_pen(4);gfx_circle(100,75,30);s=0;for(int y=0;y<150;y++)for(int x=0;x<200;x++)s+=gfx_pget(x,y)&255;printf("ring %d %06x\n",fabs(s/255-754)<3,gfx_pget(100,75));
gfx_clear(0);gfx_disc(0,0,40);s=0;for(int y=0;y<150;y++)for(int x=0;x<200;x++)s+=gfx_pget(x,y)&255;printf("quarter %d\n",fabs(s/255-1256.6)<4);gfx_pen(1);gfx_clear(0);gfx_line(-1e7,-1e7,1e7,1e7);printf("far %06x %06x\n",gfx_pget(50,50),gfx_pget(149,149));gfx_disc(1e6,1e6,5);gfx_bar(-1e6,-1e6,2e6,2e6);printf("all %d\n",n(0,0,200,150,0xffffff));
gfx_clear(0);gfx_alpha(128);gfx_color(0xffffff);gfx_bar(0,0,10,1);gfx_alpha(255);printf("half %06x\n",gfx_pget(9,0));gfx_clip(50,50,10,10);gfx_clear(0);gfx_bar(0,0,200,150);gfx_line(0,55,199,60);gfx_disc(55,55,90);gfx_text(40,40,"AAAAAAAAA");printf("clip %d\n",n(0,0,200,150,0xffffff));gfx_clip(0,0,0,0);
gfx_clear(0);gfx_pen(6);double p[]={20,20,60,20,60,60,20,60,20,20};gfx_alpha(128);gfx_polyline(p,5);printf("poly %06x %06x\n",gfx_pget(40,20),gfx_pget(60,20));gfx_alpha(255);gfx_pen(1);gfx_clear(0);gfx_box(10,10,50,40);gfx_color(0xff);gfx_fill(20,20);printf("fill %d %06x\n",n(0,0,200,150,0xff),gfx_pget(5,5));
gfx_clear(0x204060);int i=gfx_image(10,10);gfx_target(i);gfx_color(0xffff00);gfx_bar(0,0,5,10);printf("img %d %d\n",gfx_width(),gfx_imgh(i));gfx_target(0);gfx_draw(i,100,100);printf("draw %06x %06x\n",gfx_pget(101,101),gfx_pget(107,101));gfx_draw(i,-3,-3);gfx_draw(i,197,147);gfx_sprite(i,50,50,4,90);printf("spr %06x %06x\n",gfx_pget(50,40),gfx_pget(50,62));gfx_drop(i);gfx_drop(i);printf("again %d bad %d\n",gfx_image(5,5)==i,gfx_load("nai.png"));
printf("text %.1f %.1f\n",gfx_textw("abc"),gfx_textw("漢字"));printf("%06x %06x\n",gfx_hsv(120,1,1),gfx_hsv(-60,1,1));unsigned*q=gfx_pixels();q[0]=0xff0000ff;printf("%06x\n",gfx_pget(0,0));gfx_flip();return 7;}`);
await T('cc a.c -o a','');await T('a',`102030 -1 200 150
bar 100 ff8040 102030
aa 885038 885038
line 208
bres 100
disc 1
ring 1 000000
quarter 1
far ffffff ffffff
all 30000
half 808080
clip 100
poly 808080 808080
fill 1824 000000
img 10 10
draw ffff00 204060
spr ffff00 204060
again 1 bad -216
text 24.0 32.0
00ff00 ff00ff
ff0000
ERROR #7 (プログラムが 7 を返して終わりました。0 以外は失敗の印です)`);A('終わったあとの絵',px(0,0)===0xff0000&&px(101,101)===0xffff00&&ends.at(-1).st===7);A('題',win.title==='試験');
put('z.c',`#include <gfx.h>
int main(){gfx_open("z",300,200);gfx_color(255);double t=gfx_time();while(gfx_time()-t<30+rand()%20)gfx_bar(rand()%200,0,90,150);gfx_color(0xff00);for(int i=0;i<300;i++)gfx_bar(i,190,1,10);return 0;}`);await T('cc z.c -o z','');{let bad=0;for(let i=0;i<25;i++){await cmd(m,'z');if(px(299,195)!==0xff00||px(0,195)!==0xff00)bad++;}A('終わる直前の絵が残る '+bad,!bad);}
// 描いたそばから出る / show の速さ / キーとマウス / × / 止める
put('b.c',`#include <gfx.h>
int main(int n,char**v){gfx_open("b",64,64);if(n>1){if(*v[1]=='k')gfx_keepopen(1);if(*v[1]=='s')for(volatile int i=0;;i++);}gfx_color(255);gfx_bar(0,0,64,64);GEvent e;for(;;){gfx_wait(&e);printf("%d %d %d %d\\n",e.type,e.a,e.b,e.c);fflush(stdout);if(e.type==EV_CLOSE)return 0;if(e.type==EV_KEY&&e.a==27){gfx_close();return 0;}}}`);
await T('cc b.c -o b','');const go=async c=>{win=null;m.key(0,c+'\r');for(let i=0;i<200&&!win;i++)await sleep(10);await sleep(150);};
await go('b');A('そばから出る',px(3,3)===255);win.push(1,65,97,0);win.push(3,0,0x3042,0);win.mouse(5,6,1);win.push(5,5,6,1);await sleep(100);A('できごと',/1 65 97 0\n3 0 12354 0\n5 5 6 1/.test(m.text()));win.push(1,27,27,0);A('Esc',await ready(m,0,2000)&&ends.at(-1).close===1);
await go('b');m.wclose(win);A('× で終わる',await ready(m,0,1500));await go('b k');m.wclose(win);A('× を受け取る',await ready(m,0,1500)&&/8 0 0 0/.test(m.text()));await go('b s');m.wclose(win);A('× で返事がないもの',await ready(m,0,3000)&&m.wins.size===0);await go('b');m.key(0,'\x03');A('Ctrl+C',await ready(m,0,2000)&&m.wins.size===0);
put('d.c',`#include <gfx.h>
int main(){gfx_open("d",64,64);int s=0;while(!gfx_down(K_ESC)){gfx_clear(s);gfx_show();s++;}printf("%s\\n",s>5?"frames":"few");return 0;}`);await T('cc d.c -o d','');await go('d');await sleep(400);win.hold(27,1);win.hold(27,0);A('短いキー',await ready(m,0,2000)&&/frames/.test(m.text()));
{put('f.c',`#include <gfx.h>
int main(){gfx_open("f",64,64);double t=gfx_time();for(int i=0;i<60;i++)gfx_show();t=gfx_time()-t;printf("%s\\n",t>850&&t<1300?"60 fps":"?");printf("%.0f\\n",t);return 0;}`);await T('cc f.c -o f','');// 画面の合図 1 回につき 1 コマ。合図の間隔は、試験をするパソコンの時計の刻みで変わるので、実際の間隔と比べる
let n=0,s0=0,s1=0;const tick=m.tick;m.tick=function(){const t=performance.now();if(!n++)s0=t;s1=t;return tick.apply(this,arguments);};const o=await cmd(m,'f');delete m.tick;const ms=+(o.match(/^(\d+)\s*$/m)||[])[1],one=(s1-s0)/(n-1);A('画面の合図 1 回に 1 コマ',ms>0&&Math.abs(ms/60/one-1)<.2,[ms/60,one]);}
// 音
put('s.c',`#include <snd.h>
int main(){printf("%d %d\\n",snd_play("T120 L4 O4 A > A8. R <A-8 , @4 V15 C2"),snd_play("T120 Z"));printf("%.0f\\n",snd_left()/100);snd_tone(3,440,50);snd_stop();printf("%.0f\\n",snd_left());return 0;}`);snd=[];await T('cc s.c -o s','');await T('s','0 -1\n17\n0');{const N=snd.flatMap(x=>x.notes?[...x.notes]:[]),hz=[];for(let i=2;i<N.length;i+=5)hz.push(N[i].toFixed(1));A('音の高さ '+hz,hz.join()==='440.0,880.0,415.3,261.6,440.0');A('長さ',Math.abs(N[5]-N[0]-500)<.01&&Math.abs(N[10]-N[0]-1375)<.01);A('止める',snd.at(-1).stop===1);}
// ほかの言語
put('g.b09',`PROCEDURE g
DIM k,a,b,c:INTEGER; w:REAL
RUN gfx("open","B",100,80)
RUN gfx("color",$FF8000)
RUN gfx("BAR",0,0,10,10.)
RUN gfx("pget",3,3,k)
RUN gfx("textw","abcd",w)
RUN gfx("mouse",a,b,c)
PRINT k;" ";w;" ";a;b;c
ON ERROR GOTO 10
RUN gfx("line",1)
10 PRINT "err ";ERR
ON ERROR GOTO 20
RUN gfx("nai",1)
20 PRINT "err ";ERR
RUN snd("play","C")
`);await T('basic09 g.b09','');await T('g','16744448 32. -1-10\nerr 56\nerr 43');A('BASIC09 の窓',px(9,9)===0xff8000&&px(10,10)===0);
put('g.pas',`{$I gfx.inc} {$I snd.inc}
var e:GEvent; p:GPixels; i:integer; r:array[0..5] of real;
begin i:=gfx_open('P',100,80); gfx_color($00ff00); r[0]:=0;r[1]:=0;r[2]:=100;r[3]:=0;r[4]:=0;r[5]:=80; gfx_poly(r,3); p:=gfx_pixels; writeln(p^[101],' ',gfx_event(e),' ',gfx_textw('ab'):0:1,' ',K_ESC); snd_tone(0,440,10) end.`);await T('pascal g.pas','');await T('g','-16711936 0 16.0 27');A('Pascal の窓',px(1,1)===0xff00&&px(99,79)===0);
put('G.mod',`MODULE G; IMPORT Gfx, Snd; FROM InOut IMPORT WriteInt, WriteLn; VAR i,a,b,c,d: INTEGER; p: ARRAY [0..5] OF REAL;
BEGIN i:=Gfx.Open("M",100,80); Gfx.Color(255); p[0]:=0.0;p[1]:=0.0;p[2]:=100.0;p[3]:=0.0;p[4]:=0.0;p[5]:=80.0; Gfx.Poly(p,3); WriteInt(Gfx.Pget(1,1),1); WriteInt(Gfx.Event(a,b,c,d),2); WriteInt(TRUNC(Gfx.Textw("abc")),4); WriteLn; Snd.Tone(1,440,5); Snd.Wait END G.`);await T('m2 G.mod','');await T('G','255 0  24');A('Modula-2 の窓',px(1,1)===255);
for(const[c,n]of[['cc /h0/SAMPLES/draw.c -o x','draw'],['basic09 /h0/SAMPLES/BASIC09/rose.b09 -o x','rose']]){await T(c,'');await T('x','');A(n,new Set(new Uint32Array(win.o.buffer)).size>50);}
for(const c of['cc /h0/SAMPLES/ball.c -o x','cc /h0/SAMPLES/paint.c -o x','cc /h0/SAMPLES/music.c -o x','cc /h0/SAMPLES/gspeed.c -o x','basic09 /h0/SAMPLES/BASIC09/catch.b09 -o x','pascal /h0/SAMPLES/PASCAL/kaleido.pas -o x','m2 /h0/SAMPLES/MODULA2/Tree.mod -o x']){await T(c,'');if(!/gspeed/.test(c)){await go('x');await sleep(150);m.wclose(win);A(c,await ready(m,0,2500));}}
// 実行中につないだ Modula-2 のモジュールからも描ける。neo9 の中で作り直した gfx も使える
put('Pic.def','DEFINITION MODULE Pic; PROCEDURE Go; END Pic.');put('Pic.mod','IMPLEMENTATION MODULE Pic; IMPORT Gfx; PROCEDURE Go; BEGIN Gfx.Color(65280); Gfx.Bar(0,0,9,9) END Go; END Pic.');put('H.mod','MODULE H; IMPORT Gfx, Loader; VAR m: Loader.Module; ok: BOOLEAN; p: PROC; i: INTEGER; BEGIN i:=Gfx.Open("H",50,50); Loader.Load("Pic",m,ok); Loader.Lookup(m,"Go",p,ok); p END H.');await T('m2 Pic.mod',/separate/);await T('m2 H.mod','');await T('H','');A('Loader の先から描く',px(8,8)===0xff00);
await T('cc -sub /h0/SOURCE/gfx.c -o gfx','');await T('chx /h0/USER; /h0/USER/a',/fill 1824 000000[\s\S]*ff0000\nERROR #7/);m.key(0,'chx /h0/CMDS\r');await sleep(200);
A('残っていない',m.wins.size===0);console.log(`${ok} 成功, ${ng} 失敗`);m.stop();process.exit(ng?1:0);
