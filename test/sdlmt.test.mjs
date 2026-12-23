// SDL2 のスレッドの試験: node test/sdlmt.test.mjs
import {boot,cmd,ready,sleep} from './h.mjs';
let ok=0,ng=0;const m=boot({cols:120,rows:60});const A=(n,v,x='')=>{if(v)ok++;else{ng++;console.log('NG:',n,x);}};
let win=null;m.ui={open(w){win=w;},ctl(){},msg:async()=>1,paint(w){if(w.o?.length!==w.w*w.h*4)w.o=new Uint8Array(w.w*w.h*4);w.grab(w.o);},end(){}};
const put=(n,s)=>m.put('/h0/USER/'+n,new TextEncoder().encode(s)),live=()=>m.procs().map(p=>p.pid+':'+p.name).join(' ');
const C=async(n,src,want,{f='-lSDL2 -pthread',x='c',max=30000}={})=>{put(`${n}.${x}`,src);let r=await cmd(m,`cc ${n}.${x} ${f}`,90000);A(n+' コンパイル',r==='',r.slice(-600));if(want===undefined)return;r=await cmd(m,n,max);A(n,want instanceof RegExp?want.test(r):r===want,`\n  want ${want}\n  got  ${JSON.stringify(r.slice(-600))}`);};
const H='#define SDL_MAIN_HANDLED\n#include <SDL.h>\n#include <pthread.h>\n#include <stdio.h>\n#include <string.h>\n#include <stdlib.h>\n#include <os9.h>\n';
await ready(m);await cmd(m,'chd /h0/USER');
// 作る、待つ、戻り値、名前、番号、鍵 (重ねがけ)、スレッドごとの場所とまちがいの文
await C('s1',H+`static SDL_mutex*mu;static int n,gone;static SDL_TLSID k;static void dt(void*p){SDL_AtomicAdd((SDL_atomic_t*)&gone,(int)p);}
static int f(void*a){int i=(int)a;SDL_TLSSet(k,(void*)(i+1),dt);SDL_SetError("e%d",i);for(int j=0;j<20000;j++){SDL_LockMutex(mu);SDL_LockMutex(mu);n++;SDL_UnlockMutex(mu);SDL_UnlockMutex(mu);}char b[9];sprintf(b,"e%d",i);return strcmp(b,SDL_GetError())||SDL_TLSGet(k)!=(void*)(i+1)?-1:i*10;}
int main(){SDL_Init(0);mu=SDL_CreateMutex();k=SDL_TLSCreate();SDL_SetError("main");SDL_Thread*t[8];int s=0;for(int i=0;i<8;i++)if(!(t[i]=SDL_CreateThread(f,"worker",(void*)i))){puts(SDL_GetError());return 1;}int id=SDL_GetThreadID(t[0])!=SDL_ThreadID()&&!strcmp(SDL_GetThreadName(t[0]),"worker");for(int i=0;i<8;i++){int r;SDL_WaitThread(t[i],&r);s+=r;}printf("%d %d %d %d %s %d\\n",n,s,id,gone,SDL_GetError(),SDL_GetCPUCount()==F_Cores());SDL_Quit();return 0;}`,'160000 280 1 36 main 1');
// セマフォ、条件変数、時間切れ、切り離し
await C('s2',H+`static SDL_mutex*mu;static SDL_cond*c;static SDL_sem*s,*d;static int q[4],h,t,done,sum;static int w(void*a){for(;;){SDL_LockMutex(mu);while(h==t&&!done)SDL_CondWait(c,mu);if(h==t){SDL_UnlockMutex(mu);return 0;}sum+=q[h++&3];SDL_CondBroadcast(c);SDL_UnlockMutex(mu);}}
static int x(void*a){SDL_SemWait(s);SDL_SemPost(d);return 0;}static int hold(void*a){SDL_LockMutex(mu);SDL_SemPost(d);SDL_SemWait(s);SDL_UnlockMutex(mu);return 0;}
int main(){mu=SDL_CreateMutex();c=SDL_CreateCond();s=SDL_CreateSemaphore(0);d=SDL_CreateSemaphore(0);SDL_Thread*y[4];for(int i=0;i<4;i++)y[i]=SDL_CreateThread(w,0,0);for(int i=1;i<=1000;i++){SDL_LockMutex(mu);while(t-h==4)SDL_CondWait(c,mu);q[t++&3]=i;SDL_CondBroadcast(c);SDL_UnlockMutex(mu);}SDL_LockMutex(mu);done=1;SDL_CondBroadcast(c);SDL_UnlockMutex(mu);for(int i=0;i<4;i++)SDL_WaitThread(y[i],0);
for(int i=0;i<10;i++)SDL_DetachThread(SDL_CreateThread(x,0,0));for(int i=0;i<10;i++)SDL_SemPost(s);for(int i=0;i<10;i++)SDL_SemWait(d);Uint32 a=SDL_GetTicks();int r=SDL_SemWaitTimeout(s,60);SDL_LockMutex(mu);r+=SDL_CondWaitTimeout(c,mu,60);SDL_UnlockMutex(mu);a=SDL_GetTicks()-a;SDL_Thread*z=SDL_CreateThread(hold,0,0);SDL_SemWait(d);int l=SDL_TryLockMutex(mu);SDL_SemPost(s);SDL_WaitThread(z,0);int l2=SDL_TryLockMutex(mu);printf("%d %d %d %d %d\\n",sum,r,a>=118&&a<400,l,l2);return 0;}`,'500500 2 1 1 0');
// 確保を同時に。スレッドから初めてつなぐ。main があとからつないだものをスレッドが使う。pthread で作ったスレッドからも
await C('s3',H+`static void*f(void*a){unsigned s=(int)a+1;for(int i=0;i<3000;i++){s=s*1103515245+12345;int n=(s>>16)%3000+1;unsigned char*p=SDL_malloc(n);SDL_memset(p,s,n);if(i%50==0){p=SDL_realloc(p,100000);}if(p[0]!=(unsigned char)s||(i%50&&p[n-1]!=(unsigned char)s))return(void*)1;SDL_free(p);}return 0;}
int main(){pthread_t t[6];int b=0;for(int i=0;i<6;i++)pthread_create(t+i,0,f,(void*)i);for(int i=0;i<6;i++){void*r;pthread_join(t[i],&r);b+=(int)r;}printf("%d %d\\n",b,SDL_strlen("abc")==3);return 0;}`,'0 1');
// 窓は main、計算はスレッド。スレッドからできごとを送る。タイマーと音のコールバックは、main が忙しくても動く
await C('s4',H+`static SDL_atomic_t calls,ticks;static Uint32 me,ev;static int bad;static void cb(void*u,Uint8*s,int n){if(SDL_ThreadID()==me)bad++;SDL_memset(s,0,n);SDL_AtomicIncRef(&calls);}static Uint32 tm(Uint32 i,void*p){if(SDL_ThreadID()==me)bad++;SDL_AtomicIncRef(&ticks);return i;}
static int pix[320*240];static int f(void*a){int k=(int)a;for(int y=k;y<240;y+=4)for(int x=0;x<320;x++)pix[y*320+x]=0xff00ff00;SDL_Event e={0};e.type=ev;e.user.code=k;return SDL_PushEvent(&e);}
int main(){if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_TIMER)){puts(SDL_GetError());return 1;}me=SDL_ThreadID();ev=SDL_RegisterEvents(1);SDL_Window*w=SDL_CreateWindow("mt",0,0,320,240,0);SDL_Renderer*r=SDL_CreateRenderer(w,-1,0);SDL_Texture*x=SDL_CreateTexture(r,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,320,240);
SDL_AudioSpec a={0},g;a.freq=22050;a.format=AUDIO_S16SYS;a.channels=2;a.samples=512;a.callback=cb;SDL_AudioDeviceID d=SDL_OpenAudioDevice(0,0,&a,&g,0);SDL_PauseAudioDevice(d,0);SDL_AddTimer(50,tm,0);SDL_Thread*t[4];for(int i=0;i<4;i++)t[i]=SDL_CreateThread(f,"f",(void*)i);int m=0,n=0;SDL_Event e;while(n<4&&SDL_WaitEvent(&e))if(e.type==ev){m|=1<<e.user.code;n++;}for(int i=0;i<4;i++)SDL_WaitThread(t[i],0);
SDL_UpdateTexture(x,0,pix,1280);SDL_RenderCopy(r,x,0,0);SDL_RenderPresent(r);int c=SDL_AtomicGet(&calls),k=SDL_AtomicGet(&ticks);Uint32 z=SDL_GetTicks();while(SDL_GetTicks()-z<1000){}c=SDL_AtomicGet(&calls)-c;k=SDL_AtomicGet(&ticks)-k;printf("%d %d %d %d\\n",m,c>25&&c<65,k>14&&k<26,bad);if(!(c>25&&c<65&&k>14&&k<26))printf("%d %d\\n",c,k);fflush(stdout);SDL_LockAudioDevice(d);c=SDL_AtomicGet(&calls);SDL_Delay(200);c=SDL_AtomicGet(&calls)-c;SDL_UnlockAudioDevice(d);SDL_CloseAudioDevice(d);SDL_Quit();printf("%d\\n",c);return 0;}`,'15 1 1 0\n0');
A('絵',win?.o&&win.o[1]===255&&win.o[0]===0);A('窓と音が残っていない',m.wins.size===0&&m.rings.size===0);A('スレッドが残っていない',live()==='1:shell',live());
// 画像などのライブラリーと一緒に。C++ の std::thread から
await C('s5',`#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <thread>
#include <vector>
#include <cstdio>
int main(){SDL_Init(0);IMG_Init(IMG_INIT_PNG);TTF_Init();std::vector<std::thread>v;int ok[4]={};for(int i=0;i<4;i++)v.emplace_back([&,i]{TTF_Font*f=TTF_OpenFont("/h0/SYS/DejaVuSans.ttf",20+i);SDL_Surface*s=f?TTF_RenderUTF8_Blended(f,"Hello",SDL_Color{255,0,0,255}):nullptr;ok[i]=s&&s->w>30;});for(auto&t:v)t.join();printf("%d%d%d%d\\n",ok[0],ok[1],ok[2],ok[3]);}`,'1111',{x:'cc',f:'-lSDL2_image -lSDL2_ttf -lSDL2 -pthread'});
// -pthread を忘れたとき
await C('s6',H+`static int f(void*a){return 0;}int main(){SDL_Thread*t=SDL_CreateThread(f,"f",0);printf("%d %s\\n",t!=0,SDL_GetError());return 0;}`,/^0 .*-pthread/,{f:'-lSDL2'});
// 見本。それから、スレッドが残ったまま × や Ctrl+C で止めても、次が動く
{A('見本 コンパイル',await cmd(m,'cc /h0/SAMPLES/mandel_mt.c -lSDL2 -pthread -o mandel_mt',90000)==='');win=null;m.key(0,'mandel_mt\r');for(let i=0;i<300&&!/ミリ秒/.test(win?.title||'');i++)await sleep(50);A('見本 '+win?.title,/^スレッド \d+ 本/.test(win?.title||'')&&new Set(new Uint32Array(win.o.buffer)).size>200);m.wclose(win);A('見本 終わり',await ready(m,0,3000)&&live()==='1:shell',live());}
await C('s7',H+`static volatile int z;static int f(void*a){SDL_Delay(50);for(;;)z++;}int main(){SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_TIMER);SDL_CreateWindow("x",0,0,50,50,0);SDL_AudioSpec a={0};a.freq=48000;a.format=AUDIO_F32SYS;a.channels=2;a.samples=512;SDL_PauseAudioDevice(SDL_OpenAudioDevice(0,0,&a,0,0),0);SDL_mutex*q=SDL_CreateMutex();SDL_Thread*t=0;for(int i=0;i<4;i++)t=SDL_CreateThread(f,0,0);SDL_WaitThread(t,0);}`);
for(let k=0;k<2;k++){win=null;m.key(0,'s7\r');for(let i=0;i<300&&!win;i++)await sleep(10);await sleep(400);if(k)m.key(0,'\x03');else m.wclose(win);A(k?'Ctrl+C':'×',await ready(m,0,5000)&&live()==='1:shell'&&m.wins.size===0&&m.rings.size===0,live());}
A('止めたあと',await cmd(m,'s1',30000)==='160000 280 1 36 main 1');
A('終わりに何も残らない',live()==='1:shell',live());console.log(`${ok} 成功, ${ng} 失敗`);m.stop();process.exit(ng?1:0);