// SDL2 の試験: node test/sdl.test.mjs
import {boot,cmd,ready,sleep} from './h.mjs';
let ok=0,ng=0;const m=boot({cols:120,rows:60}),enc=new TextEncoder();const A=(n,v)=>{if(v)ok++;else{ng++;console.log('NG:',n);}};
const T=async(c,want,max=60000)=>{const r=await cmd(m,c,max);const p=want instanceof RegExp?want.test(r):r===want;if(p)ok++;else{ng++;console.log('NG:',c,'\n  want',String(want),'\n  got ',JSON.stringify(r.slice(-900)));}return r;};
const put=(n,s)=>m.put('/h0/USER/'+n,enc.encode(s));let win=null,ctl=[];m.ui={open(w){win=w;},ctl(w,op,a){ctl.push([op,a]);},msg:async s=>{ctl.push(['msg',s]);return 1;},paint(w){if(w.o?.length!==w.w*w.h*4)w.o=new Uint8Array(w.w*w.h*4);w.grab(w.o);},end(){}};
const px=(x,y)=>{const i=(y*win.w+x)*4;return win.o[i]<<16|win.o[i+1]<<8|win.o[i+2];};const go=async c=>{win=null;m.key(0,c+'\r');for(let i=0;i<300&&!win;i++)await sleep(10);await sleep(250);};
await ready(m);await T('chd /h0/USER','');
put('a.c',String.raw`#include <SDL.h>
#include <stdio.h>
#include <math.h>
static int calls;static void cb(void*u,Uint8*s,int n){SDL_memset(s,0,n);calls++;}static Uint32 tm(Uint32 i,void*p){++*(int*)p;return i;}
int main(int c,char**v){if(SDL_Init(SDL_INIT_EVERYTHING)){puts(SDL_GetError());return 1;}SDL_Window*w=SDL_CreateWindow("試験",0,0,320,240,SDL_WINDOW_RESIZABLE);SDL_Renderer*r=SDL_CreateRenderer(w,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
SDL_AudioSpec a={0},g;a.freq=22050;a.format=AUDIO_S16SYS;a.channels=2;a.samples=512;a.callback=cb;SDL_AudioDeviceID d=SDL_OpenAudioDevice(0,0,&a,&g,0);SDL_PauseAudioDevice(d,0);int t=0;SDL_AddTimer(50,tm,&t);
Uint32 t0=SDL_GetTicks();for(int i=0;i<60;i++){SDL_PumpEvents();SDL_SetRenderDrawColor(r,16,32,64,255);SDL_RenderClear(r);SDL_SetRenderDrawColor(r,255,128,0,255);SDL_Rect q={10,10,50,30};SDL_RenderFillRect(r,&q);SDL_RenderPresent(r);}t0=SDL_GetTicks()-t0;
printf("%d %d %d %d\n",t0>850&&t0<2500,t*1000>t0*14&&t*1000<t0*26,calls*1000>t0*30&&calls*1000<t0*70,d>0);SDL_SetError("x %d %s",5,"y");puts(SDL_GetError());
SDL_RWops*o=SDL_RWFromFile("rw.txt","w+");SDL_RWwrite(o,"hello world",1,11);SDL_RWseek(o,6,RW_SEEK_SET);char k[9]={0};SDL_RWread(o,k,1,5);printf("%s %d\n",k,(int)SDL_RWsize(o));SDL_RWclose(o);o=SDL_RWFromFP(fopen("rw.txt","r"),1);printf("%d\n",(int)SDL_RWsize(o));SDL_RWclose(o);fflush(stdout);
SDL_Event e;while(SDL_WaitEvent(&e)){if(e.type==SDL_QUIT){puts("quit");break;}if(e.type==SDL_KEYDOWN)printf("key %s\n",SDL_GetKeyName(e.key.keysym.sym));if(e.type==SDL_TEXTINPUT)printf("text %s\n",e.text.text);if(e.type==SDL_WINDOWEVENT&&e.window.event==SDL_WINDOWEVENT_SIZE_CHANGED){printf("size %d %d\n",e.window.data1,e.window.data2);SDL_RenderClear(r);SDL_RenderPresent(r);}if(e.type==SDL_MOUSEBUTTONDOWN){printf("btn %d %d %d\n",e.button.button,e.button.x,e.button.y);SDL_SetWindowTitle(w,"新しい題");int b;SDL_MessageBoxButtonData B[2]={{0,7,"A"},{0,9,"B"}};SDL_MessageBoxData M={0,w,"T","本文",2,B,0};SDL_ShowMessageBox(&M,&b);printf("msg %d\n",b);SDL_SetRelativeMouseMode(1);}if(e.type==SDL_MOUSEMOTION&&SDL_GetRelativeMouseMode())printf("rel %d %d\n",e.motion.xrel,e.motion.yrel);if(e.type==SDL_CONTROLLERDEVICEADDED)printf("pad %d\n",SDL_GameControllerOpen(e.cdevice.which)!=0);if(e.type==SDL_CONTROLLERBUTTONDOWN)printf("pbtn %s\n",SDL_GameControllerGetStringForButton(e.cbutton.button));fflush(stdout);}
SDL_Quit();return 0;}`);
await T('cc a.c -lSDL2 -o a','',90000);await go('a');A('窓',win&&win.title==='試験'&&win.w===320);await sleep(1500);A('絵',px(20,20)===0xff8000&&px(100,100)===0x102040);
win.push(1,65,97,4<<8);win.push(2,65,0,4<<8);win.push(3,0,0x3042,0);win.push(5,30,40,1);await sleep(200);win.push(10,5,-3,0);win.push(9,400,300,0);await sleep(200);const pad=m.w.get(win.id).pad;A('ゲームパッドの場所',!!pad);pad[0]=1;await sleep(100);pad[1]=1;await sleep(100);const W=win;m.wclose(win);A('終わり',await ready(m,0,3000));
{const t=m.text();A('時刻など '+t.slice(-700),/1 1 1 1\nx 5 y\nworld 11\n11\n/.test(t));A('入力 '+t.slice(-500),/key A\ntext a\ntext あ\nbtn 1 30 40\nT\n本文\nmsg 9\n/.test(t)&&/rel 5 -3\nsize 400 300/.test(t)&&/pad 1\npbtn a\nquit/.test(t));A('題',W.title==='新しい題'&&W.w===400);A('操作',ctl.some(x=>x[0]==='msg'&&/^T\n本文\n\x01A\x01B$/.test(x[1]))&&ctl.some(x=>x[0]===5&&x[1]===1));}
put('b.c',`#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_mixer.h>
#include <stdio.h>
int main(){SDL_Init(SDL_INIT_AUDIO);TTF_Init();TTF_Font*f=TTF_OpenFont("/h0/SYS/DejaVuSans.ttf",24);if(!f){puts(TTF_GetError());return 1;}SDL_Surface*s=TTF_RenderUTF8_Blended(f,"Hello",(SDL_Color){255,0,0,255});printf("%d %d\\n",s->w>50&&s->w<80,s->h>20&&s->h<40);printf("%d %d\\n",IMG_SavePNG(s,"t.png"),IMG_SaveJPG(s,"t.jpg",90));SDL_Surface*p=IMG_Load("t.png"),*j=IMG_Load("t.jpg");printf("%d %d\\n",p&&p->w==s->w,j&&j->h==s->h);
Uint8 w[44+8000]="RIFF____WAVEfmt ";*(int*)(w+4)=8036;*(int*)(w+16)=16;*(short*)(w+20)=1;*(short*)(w+22)=1;*(int*)(w+24)=8000;*(int*)(w+28)=16000;*(short*)(w+32)=2;*(short*)(w+34)=16;memcpy(w+36,"data",4);*(int*)(w+40)=8000;FILE*o=fopen("t.wav","w");fwrite(w,1,sizeof w,o);fclose(o);
printf("%d\\n",Mix_OpenAudio(44100,MIX_DEFAULT_FORMAT,2,1024));printf("%x\\n",Mix_Init(MIX_INIT_OGG|MIX_INIT_MP3|MIX_INIT_FLAC));Mix_Chunk*c=Mix_LoadWAV("t.wav");printf("%d\\n",Mix_PlayChannel(-1,c,0));Uint32 t=SDL_GetTicks();while(Mix_Playing(-1))SDL_Delay(10);t=SDL_GetTicks()-t;printf("%d\\n",t>380&&t<800);Mix_CloseAudio();SDL_Quit();return 0;}`);await T('cc b.c -lSDL2_image -lSDL2_ttf -lSDL2_mixer -o b','');await T('b','1 1\n0 0\n1 1\n0\n19\n0\n1');
put('c.cc',`#include <SDL.h>
#include <string>
#include <vector>
int main(int,char**){SDL_Init(SDL_INIT_VIDEO);std::vector<SDL_Window*>v;for(int i=0;i<3;i++)v.push_back(SDL_CreateWindow(std::to_string(i).c_str(),0,0,50,50,0));SDL_Log("%d",(int)SDL_GetWindowID(v[2]));SDL_Delay(100);for(auto w:v)SDL_DestroyWindow(w);SDL_Quit();}`);await T('cc c.cc -lSDL2 -o c','');win=null;await T('c',/INFO: 3/);A('窓 3 つ',m.wins.size===0&&win.title==='2');
put('s.pas',"function ticks: integer; external 'SDL2' name 'SDL_GetTicks'; procedure delay_(ms: integer); external 'SDL2' name 'SDL_Delay'; var t: integer; begin t := ticks; delay_(50); t := ticks - t; writeln((t >= 49) and (t < 90)) end.");await T('pascal s.pas; s','TRUE');
put('i.c','#define SDL_MAIN_HANDLED\n#include <SDL.h>\nint main(){SDL_Init(SDL_INIT_VIDEO);SDL_CreateWindow("i",0,0,50,50,0);for(volatile int i=0;;i++);}');await T('cc i.c -lSDL2 -o i','');await go('i');m.wclose(win);A('× で返事がないもの',await ready(m,0,5000));
put('y.c','#include <stdlib.h>\n#include <stdio.h>\n#include <float.h>\nint main(){printf("%d\\n",system("echo hi \\"a  b\\"")>>8);return FLT_DIG!=6;}');await T('cc y.c; y','hi a  b\n0');
for(const[s,l]of[['blocks','-lSDL2'],['sdltext','-lSDL2_ttf -lSDL2_image']]){await T(`cc /h0/SAMPLES/${s}.c ${l} -o x`,'');await go('x');await sleep(300);A(s,win&&new Set(new Uint32Array(win.o.buffer)).size>8);m.wclose(win);A(s+' 終わり',await ready(m,0,3000));}
A('残っていない',m.wins.size===0&&m.rings.size===0);console.log(`${ok} 成功, ${ng} 失敗`);m.stop();process.exit(ng?1:0);
