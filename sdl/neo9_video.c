/* neo9 用の SDL の窓、マウス、キー */
#define _GNU_SOURCE
#include "../../SDL_internal.h"
#include "SDL.h"
#include "SDL_video.h"
#include "SDL_mouse.h"
#include "SDL_timer.h"
#include "../SDL_sysvideo.h"
#include "../SDL_pixels_c.h"
#include "../../events/SDL_events_c.h"
#include "../../events/SDL_mouse_c.h"
#include "../../events/SDL_keyboard_c.h"
#include "neo9.h"
#include <wasm_simd128.h>

typedef struct{N9Win w;uint32_t*surface;int wr,full,gl;}Data;

static N9Win*glwin;static int glrefs;static void(*glclose)(void);
static void bufs(Data*d,int w,int h,int first){
    uint32_t*old[4]={d->w.back,d->w.buf[0],d->w.buf[1],d->w.buf[2]};
    size_t n=(size_t)w*h*4;
    if(d->gl){d->w.w=w;d->w.h=h;d->w.mode=1;if(!first)F_WinCtl(&d->w,WC_SIZE,0);return;}   /* GPU で描く窓には、絵の場所は要らない */
    for(int i=0;i<3;i++){d->w.buf[i]=SDL_SIMDAlloc(n);SDL_memset4(d->w.buf[i],0xff000000,n/4);}
    d->w.back=d->w.buf[0];d->w.w=w;d->w.h=h;d->wr=0;d->w.mode=1;
    __atomic_store_n(&d->w.ready,1,__ATOMIC_SEQ_CST);
    if(!first){F_WinCtl(&d->w,WC_SIZE,0);for(int i=1;i<4;i++)SDL_SIMDFree(old[i]);}
}
static int N9_CreateWindow(_THIS,SDL_Window*win){
    Data*d=SDL_calloc(1,sizeof*d);if(!d)return SDL_OutOfMemory();
    d->w.ver=2;d->w.keepopen=1;d->w.title=win->title?win->title:"SDL";d->w.mx=d->w.my=-1;d->gl=(win->flags&SDL_WINDOW_OPENGL)!=0;__atomic_store_n(&d->w.ready,1,__ATOMIC_SEQ_CST);bufs(d,win->w,win->h,1);
    if(F_Win(&d->w)<0){SDL_free(d);return SDL_SetError("cannot open a window");}
    win->driverdata=d;if(win->flags&SDL_WINDOW_RESIZABLE)F_WinCtl(&d->w,WC_RESIZABLE,1);
    SDL_SetMouseFocus(win);SDL_SetKeyboardFocus(win);return 0;}
static void N9_DestroyWindow(_THIS,SDL_Window*win){Data*d=win->driverdata;if(!d)return;if(glwin==&d->w){glclose();glwin=0;glrefs=0;}F_WinCtl(&d->w,WC_CLOSE,0);for(int i=0;i<3;i++)SDL_SIMDFree(d->w.buf[i]);SDL_SIMDFree(d->surface);SDL_free(d);win->driverdata=NULL;}
static void N9_SetWindowTitle(_THIS,SDL_Window*win){Data*d=win->driverdata;if(d){d->w.title=win->title?win->title:"";F_WinCtl(&d->w,WC_TITLE,0);}}
static void N9_SetWindowSize(_THIS,SDL_Window*win){Data*d=win->driverdata;if(d&&(d->w.w!=win->w||d->w.h!=win->h))bufs(d,win->w,win->h,0);}
static void N9_SetWindowResizable(_THIS,SDL_Window*win,SDL_bool on){Data*d=win->driverdata;if(d)F_WinCtl(&d->w,WC_RESIZABLE,on);}
static void N9_SetWindowFullscreen(_THIS,SDL_Window*win,SDL_VideoDisplay*disp,SDL_bool on){Data*d=win->driverdata;if(d&&d->full!=on){d->full=on;F_WinCtl(&d->w,WC_FULL,on);if(!on)SDL_SendWindowEvent(win,SDL_WINDOWEVENT_RESIZED,win->windowed.w,win->windowed.h);}}
static void N9_SetWindowMouseGrab(_THIS,SDL_Window*win,SDL_bool on){}
static void N9_ShowWindow(_THIS,SDL_Window*win){SDL_SetMouseFocus(win);SDL_SetKeyboardFocus(win);}
static int N9_CreateFB(_THIS,SDL_Window*win,Uint32*format,void**pixels,int*pitch){Data*d=win->driverdata;int w,h;SDL_GetWindowSizeInPixels(win,&w,&h);
    if(d->w.w!=w||d->w.h!=h)bufs(d,w,h,0);SDL_SIMDFree(d->surface);d->surface=SDL_SIMDAlloc((size_t)w*h*4);if(!d->surface)return SDL_OutOfMemory();SDL_memset(d->surface,0,(size_t)w*h*4);
    *format=SDL_PIXELFORMAT_XBGR8888;*pixels=d->surface;*pitch=w*4;return 0;}
/* 出来上がった絵を渡す。濃さのバイトを 255 にしながら写す */
static int N9_UpdateFB(_THIS,SDL_Window*win,const SDL_Rect*r,int nr){Data*d=win->driverdata;if(!d->surface)return SDL_SetError("no surface");
    size_t n=(size_t)d->w.w*d->w.h,i=0;uint32_t*o=d->w.buf[d->wr];const uint32_t*s=d->surface;v128_t A=wasm_i32x4_splat(0xff000000);
    for(;i+4<=n;i+=4)wasm_v128_store(o+i,wasm_v128_or(wasm_v128_load(s+i),A));for(;i<n;i++)o[i]=s[i]|0xff000000;
    d->wr=__atomic_exchange_n(&d->w.ready,d->wr|4,__ATOMIC_SEQ_CST)&3;NEO9_AudioPump();F_ID();return 0;}
/* ----- OpenGL ----- 命令はモジュール gl が受け取り、GPU 係のスレッドが描く。つながりは 1 つのプロセスに 1 つ */
static int glmod=-1,glsync=1;static int(*glopen)(void*,int,int,int);static void(*glswap)(int,int,int,void*);
static int N9_GL_Load(_THIS,const char*path){if(glmod>=0)return 0;int m=F_Link("gl");if(m<0)return SDL_SetError("module gl not found");glmod=m;glopen=(void*)F_Entry(m,"gl_open");glswap=(void*)F_Entry(m,"gl_swap");glclose=(void*)F_Entry(m,"gl_close");return 0;}
static void*N9_GL_Proc(_THIS,const char*n){if(glmod<0)return 0;int e=F_Entry(glmod,n);if(e<0){char b[80];size_t l=SDL_strlcpy(b,n,sizeof b);if(l>3&&l<80&&(!SDL_strcmp(b+l-3,"OES")||!SDL_strcmp(b+l-3,"EXT")||!SDL_strcmp(b+l-3,"ARB"))){b[l-3]=0;e=F_Entry(glmod,b);}}return e<0?0:(void*)e;}
static void N9_GL_Unload(_THIS){}
static SDL_GLContext N9_GL_Create(_THIS,SDL_Window*win){Data*d=win->driverdata;if(!d||N9_GL_Load(_this,0)<0)return 0;if(glrefs&&glwin==&d->w){glrefs++;return(SDL_GLContext)&glrefs;}if(glrefs){SDL_SetError("only one window can use OpenGL");return 0;}
    int desk=!(_this->gl_config.profile_mask&SDL_GL_CONTEXT_PROFILE_ES);if(glopen(&d->w,d->w.w,d->w.h,(_this->gl_config.multisamplebuffers||_this->gl_config.multisamplesamples>1?_this->gl_config.multisamplesamples:0)|desk<<8)<0){SDL_SetError("WebGL2 is not available");return 0;}glwin=&d->w;glrefs=1;glsync=0;return(SDL_GLContext)&glrefs;}
static int N9_GL_Current(_THIS,SDL_Window*win,SDL_GLContext c){if(win&&c&&win->driverdata&&&((Data*)win->driverdata)->w!=glwin)return SDL_SetError("only one window can use OpenGL");return 0;}
static int N9_GL_SetInt(_THIS,int i){glsync=i!=0;return 0;}static int N9_GL_GetInt(_THIS){return glsync;}
static int N9_GL_Swap(_THIS,SDL_Window*win){Data*d=win->driverdata;if(d->w.w!=win->w||d->w.h!=win->h)bufs(d,win->w,win->h,0);glswap(glsync,d->w.w,d->w.h,0);NEO9_AudioPump();return 0;}
static void N9_GL_Delete(_THIS,SDL_GLContext c){if(glrefs&&!--glrefs){glclose();glwin=0;}}
static void N9_DestroyFB(_THIS,SDL_Window*win){Data*d=win->driverdata;if(d){SDL_SIMDFree(d->surface);d->surface=NULL;}}

/* 画面のコマに合わせて待つ (1 秒に 60 回)。SDL_RENDERER_PRESENTVSYNC のとき */
__attribute__((target("atomics"))) static void sleepon(int*p,int v){__builtin_wasm_memory_atomic_wait32(p,v,50000000);}
void NEO9_VSync(void){static double due;static int seen;SDL_VideoDevice*v=SDL_GetVideoDevice();SDL_Window*win=v?v->windows:NULL;if(!win||!win->driverdata){SDL_Delay(16);return;}Data*d=win->driverdata;
    for(;;){int f;while((f=__atomic_load_n(&d->w.frame,__ATOMIC_SEQ_CST))==seen){sleepon(&d->w.frame,seen);F_ID();NEO9_AudioPump();}seen=f;if(F_Tick()>=due-4)break;}double n=F_Tick();if(n-due>60)due=n;due+=1000./60;}

/* ----- ゲームパッド ----- 画面のスレッドが毎コマ書いてくれる状態を、SDL の仮想ジョイスティックに移す */
#include "SDL_gamecontroller.h"
static struct{int on,btn,ax[6];}pads[4];static SDL_Joystick*js[4];static int padreg;
static void gamepads(void){if(!SDL_WasInit(SDL_INIT_JOYSTICK))return;if(!padreg){padreg=1;F_WinCtl(pads,WC_PAD,0);}
    static const unsigned char M[17]={SDL_CONTROLLER_BUTTON_A,SDL_CONTROLLER_BUTTON_B,SDL_CONTROLLER_BUTTON_X,SDL_CONTROLLER_BUTTON_Y,SDL_CONTROLLER_BUTTON_LEFTSHOULDER,SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,255,255,SDL_CONTROLLER_BUTTON_BACK,SDL_CONTROLLER_BUTTON_START,SDL_CONTROLLER_BUTTON_LEFTSTICK,SDL_CONTROLLER_BUTTON_RIGHTSTICK,SDL_CONTROLLER_BUTTON_DPAD_UP,SDL_CONTROLLER_BUTTON_DPAD_DOWN,SDL_CONTROLLER_BUTTON_DPAD_LEFT,SDL_CONTROLLER_BUTTON_DPAD_RIGHT,SDL_CONTROLLER_BUTTON_GUIDE};
    for(int i=0;i<4;i++){int on=pads[i].on;if(on&&!js[i]){int d=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,6,15,0);if(d>=0)js[i]=SDL_JoystickOpen(d);}
        else if(!on&&js[i]){int id=SDL_JoystickInstanceID(js[i]);SDL_JoystickClose(js[i]);js[i]=0;for(int d=SDL_NumJoysticks()-1;d>=0;d--)if(SDL_JoystickGetDeviceInstanceID(d)==id)SDL_JoystickDetachVirtual(d);}
        if(js[i]){for(int b=0;b<17;b++)if(M[b]<15)SDL_JoystickSetVirtualButton(js[i],M[b],pads[i].btn>>b&1);for(int a=0;a<6;a++)SDL_JoystickSetVirtualAxis(js[i],a,(Sint16)pads[i].ax[a]);}}}
static void utf8(int c,char*b){if(c<0x80)*b++=c;else if(c<0x800){*b++=0xc0|c>>6;*b++=0x80|(c&63);}else if(c<0x10000){*b++=0xe0|c>>12;*b++=0x80|(c>>6&63);*b++=0x80|(c&63);}else{*b++=0xf0|c>>18;*b++=0x80|(c>>12&63);*b++=0x80|(c>>6&63);*b++=0x80|(c&63);}*b=0;}
static void button(SDL_Window*win,int down,int c){if(c&1)SDL_SendMouseButton(win,0,down,SDL_BUTTON_LEFT);if(c&2)SDL_SendMouseButton(win,0,down,SDL_BUTTON_RIGHT);if(c&4)SDL_SendMouseButton(win,0,down,SDL_BUTTON_MIDDLE);}
static int busy;
static void N9_PumpEvents(_THIS){
    F_ID();NEO9_AudioPump();NEO9_TimerPump();if(busy)return;busy=1;gamepads();
    for(SDL_Window*win=_this->windows,*next;win;win=next){next=win->next;Data*d=win->driverdata;if(!d)continue;
        while(__atomic_load_n(&d->w.head,__ATOMIC_SEQ_CST)!=d->w.tail){N9Event e=d->w.ev[d->w.tail&255];__atomic_store_n(&d->w.tail,d->w.tail+1,__ATOMIC_SEQ_CST);char t[8];
            switch(e.type){
            case 1:{SDL_Scancode s=(e.c>>8)&511;int ch=e.b;if(ch>='A'&&ch<='Z')ch+=32;
                /* 配列の違い (日本語キーボードなど) は、実際に打たれた文字から覚える */
                if(ch>32&&ch<127&&s&&!(SDL_GetModState()&(KMOD_SHIFT|KMOD_CTRL|KMOD_ALT))&&SDL_GetKeyFromScancode(s)!=ch&&s<SDL_SCANCODE_KP_DIVIDE){SDL_Keycode k=ch;SDL_SetKeymap(s,&k,1,SDL_FALSE);}
                if(s)SDL_SendKeyboardKey(SDL_PRESSED,s);if(e.b>=32&&e.b!=127){utf8(e.b,t);SDL_SendKeyboardText(t);}break;}
            case 2:{SDL_Scancode s=(e.c>>8)&511;if(s)SDL_SendKeyboardKey(SDL_RELEASED,s);break;}
            case 3:utf8(e.b,t);SDL_SendKeyboardText(t);break;
            case 4:if(!SDL_GetRelativeMouseMode())SDL_SendMouseMotion(win,0,0,e.a,e.b);break;
            case 5:case 6:if(!SDL_GetRelativeMouseMode())SDL_SendMouseMotion(win,0,0,e.a,e.b);button(win,e.type==5?SDL_PRESSED:SDL_RELEASED,e.c);break;
            case 7:SDL_SendMouseWheel(win,0,0,(float)-e.c,SDL_MOUSEWHEEL_NORMAL);break;
            case 8:SDL_SendWindowEvent(win,SDL_WINDOWEVENT_CLOSE,0,0);break;
            case 9:if(e.a!=win->w||e.b!=win->h)SDL_SendWindowEvent(win,SDL_WINDOWEVENT_RESIZED,e.a,e.b);break;
            case 10:if(SDL_GetRelativeMouseMode())SDL_SendMouseMotion(win,0,1,e.a,e.b);break;
            case 11:SDL_SetKeyboardFocus(e.a?win:NULL);if(e.a)SDL_SetMouseFocus(win);break;
            case 12:if(win->flags&SDL_WINDOW_FULLSCREEN)SDL_SetWindowFullscreen(win,0);break;}}}
    busy=0;}

static SDL_Cursor*N9_Cursor(int k){SDL_Cursor*c=SDL_calloc(1,sizeof*c);if(c)c->driverdata=(void*)(intptr_t)(k+1);return c;}
static SDL_Cursor*N9_SystemCursor(SDL_SystemCursor id){return N9_Cursor(id);}static SDL_Cursor*N9_ImageCursor(SDL_Surface*s,int x,int y){return N9_Cursor(0);}static void N9_FreeCursor(SDL_Cursor*c){SDL_free(c);}
static int N9_ShowCursor(SDL_Cursor*c){SDL_VideoDevice*v=SDL_GetVideoDevice();for(SDL_Window*w=v->windows;w;w=w->next)if(w->driverdata)F_WinCtl(&((Data*)w->driverdata)->w,WC_CURSOR,c?(int)(intptr_t)c->driverdata:0);return 0;}
static int N9_Relative(SDL_bool on){SDL_Window*w=SDL_GetKeyboardFocus();if(w&&w->driverdata)F_WinCtl(&((Data*)w->driverdata)->w,WC_LOCK,on);return 0;}
static int N9_SetClipboard(_THIS,const char*s){F_WinCtl((void*)s,WC_CLIP,SDL_strlen(s));SDL_free(_this->clipboard_text);_this->clipboard_text=SDL_strdup(s);return 0;}
static char*N9_GetClipboard(_THIS){return SDL_strdup(_this->clipboard_text?_this->clipboard_text:"");}static SDL_bool N9_HasClipboard(_THIS){return _this->clipboard_text&&*_this->clipboard_text;}
static void N9_StartText(_THIS){SDL_Window*w=SDL_GetKeyboardFocus();if(w&&w->driverdata)F_WinCtl(&((Data*)w->driverdata)->w,WC_TEXT,1);}static void N9_StopText(_THIS){}

static int N9_SetDisplayMode(_THIS,SDL_VideoDisplay*d,SDL_DisplayMode*m){return 0;}
static int N9_VideoInit(_THIS){SDL_DisplayMode m;SDL_zero(m);int s=F_WinCtl(0,WC_SCREEN,0);if(s<=0)s=1280|720<<16;m.format=SDL_PIXELFORMAT_XBGR8888;m.w=s&65535;m.h=s>>16;m.refresh_rate=60;if(SDL_AddBasicVideoDisplay(&m)<0)return-1;SDL_AddDisplayMode(&_this->displays[0],&m);
    static const short S[][2]={{1920,1080},{1600,900},{1280,1024},{1280,960},{1280,720},{1024,768},{800,600},{640,480},{640,400},{320,240},{320,200}};for(int i=0;i<11;i++){m.w=S[i][0];m.h=S[i][1];SDL_AddDisplayMode(&_this->displays[0],&m);}
    SDL_Mouse*M=SDL_GetMouse();M->CreateCursor=N9_ImageCursor;M->CreateSystemCursor=N9_SystemCursor;M->ShowCursor=N9_ShowCursor;M->FreeCursor=N9_FreeCursor;M->SetRelativeMouseMode=N9_Relative;SDL_SetDefaultCursor(N9_Cursor(0));return 0;}
static void N9_VideoQuit(_THIS){}
static void N9_Delete(SDL_VideoDevice*d){SDL_free(d);}
/* 知らせの箱: 端末に出し、窓の画面側にも出してもらう */
static int N9_MessageBox(const SDL_MessageBoxData*b,int*id){static char t[2000];SDL_snprintf(t,sizeof t,"%s\n%s\n",b->title?b->title:"",b->message?b->message:"");I_Write(2,t,SDL_strlen(t));for(int i=0;i<b->numbuttons&&i<6;i++){SDL_strlcat(t,"\1",sizeof t);SDL_strlcat(t,b->buttons[i].text,sizeof t);}int r=F_WinCtl(t,WC_MSG,SDL_strlen(t));if(id)*id=r>=0&&r<b->numbuttons?b->buttons[r].buttonid:b->numbuttons?b->buttons[0].buttonid:0;return 0;}
static SDL_VideoDevice*N9_Create(void){SDL_VideoDevice*d=SDL_calloc(1,sizeof*d);if(!d){SDL_OutOfMemory();return 0;}
    d->VideoInit=N9_VideoInit;d->VideoQuit=N9_VideoQuit;d->PumpEvents=N9_PumpEvents;d->SetDisplayMode=N9_SetDisplayMode;d->CreateSDLWindow=N9_CreateWindow;d->DestroyWindow=N9_DestroyWindow;d->SetWindowTitle=N9_SetWindowTitle;d->SetWindowSize=N9_SetWindowSize;d->SetWindowResizable=N9_SetWindowResizable;d->SetWindowFullscreen=N9_SetWindowFullscreen;d->SetWindowMouseGrab=N9_SetWindowMouseGrab;d->ShowWindow=N9_ShowWindow;d->RaiseWindow=N9_ShowWindow;
    d->CreateWindowFramebuffer=N9_CreateFB;d->UpdateWindowFramebuffer=N9_UpdateFB;d->DestroyWindowFramebuffer=N9_DestroyFB;d->SetClipboardText=N9_SetClipboard;d->GetClipboardText=N9_GetClipboard;d->HasClipboardText=N9_HasClipboard;d->GL_LoadLibrary=N9_GL_Load;d->GL_GetProcAddress=N9_GL_Proc;d->GL_UnloadLibrary=N9_GL_Unload;d->GL_CreateContext=N9_GL_Create;d->GL_MakeCurrent=N9_GL_Current;d->GL_SetSwapInterval=N9_GL_SetInt;d->GL_GetSwapInterval=N9_GL_GetInt;d->GL_SwapWindow=N9_GL_Swap;d->GL_DeleteContext=N9_GL_Delete;d->StartTextInput=N9_StartText;d->StopTextInput=N9_StopText;d->free=N9_Delete;d->quirk_flags=VIDEO_DEVICE_QUIRK_DISABLE_UNSET_FULLSCREEN_ON_MINIMIZE;return d;}
VideoBootStrap DUMMY_bootstrap={"neo9","neo9 windows",N9_Create,N9_MessageBox};
