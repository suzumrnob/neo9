/* neo9 用の SDL の音。輪になった場所 (リング) に波形を入れておくと、音のスレッド (AudioWorklet) が直接読んで鳴らす。
   SDL のコールバックは、できごとの受け取り・待ち・画面への出力のときに呼ぶ (別のスレッドは使わない) */
#include "../../SDL_internal.h"
#include "SDL_audio.h"
#include "../SDL_sysaudio.h"
#include "../SDL_audio_c.h"
#include "neo9.h"
#define CAP 32768
struct SDL_PrivateAudioData{int rate,ch;int cap;float*buf;int rd,wr;int busy;int want;struct SDL_PrivateAudioData*next;SDL_AudioDevice*dev;};
static struct SDL_PrivateAudioData*list;
#undef _THIS
#define _THIS SDL_AudioDevice *this
static void feed(struct SDL_PrivateAudioData*h,const float*s,int n){unsigned w=h->wr;for(int i=0;i<n;i++,w++)for(int c=0;c<h->ch;c++)h->buf[(w&(CAP-1))*h->ch+c]=*s++;__atomic_store_n(&h->wr,(int)w,__ATOMIC_SEQ_CST);}
static void process(_THIS){struct SDL_PrivateAudioData*h=this->hidden;const int len=this->callbackspec.size,n=this->spec.samples;
    if(!SDL_AtomicGet(&this->enabled)||SDL_AtomicGet(&this->paused)){if(this->stream)SDL_AudioStreamClear(this->stream);SDL_memset(this->work_buffer,this->spec.silence,this->spec.size);feed(h,(float*)this->work_buffer,n);return;}
    if(!this->stream)this->callbackspec.callback(this->callbackspec.userdata,this->work_buffer,len);
    else{while(SDL_AudioStreamAvailable(this->stream)<(int)this->spec.size){this->callbackspec.callback(this->callbackspec.userdata,this->work_buffer,len);if(SDL_AudioStreamPut(this->stream,this->work_buffer,len)==-1){SDL_AudioStreamClear(this->stream);SDL_AtomicSet(&this->enabled,0);break;}}if(SDL_AudioStreamGet(this->stream,this->work_buffer,this->spec.size)!=(int)this->spec.size)SDL_memset(this->work_buffer,this->spec.silence,this->spec.size);}
    feed(h,(float*)this->work_buffer,n);}
void NEO9_AudioPump(void){for(struct SDL_PrivateAudioData*h=list,*nx;h;h=nx){nx=h->next;if(h->busy||!h->dev)continue;h->busy=1;for(;;){int q=(int)((unsigned)h->wr-(unsigned)__atomic_load_n(&h->rd,__ATOMIC_SEQ_CST));if(q>=h->want||q+h->dev->spec.samples>CAP)break;process(h->dev);}h->busy=0;}}
/* SDL_LockAudioDevice の間は、コールバックを呼ばない */
static void N9_Lock(_THIS){if(this->hidden)this->hidden->busy+=2;}static void N9_Unlock(_THIS){if(this->hidden)this->hidden->busy-=2;}
static void N9_Close(_THIS){struct SDL_PrivateAudioData*h=this->hidden,**p;if(!h)return;for(p=&list;*p;p=&(*p)->next)if(*p==h){*p=h->next;break;}h->ch=-1;F_Audio(h);SDL_free(h->buf);SDL_free(h);this->hidden=NULL;}
static int N9_Open(_THIS,const char*name){struct SDL_PrivateAudioData*h=SDL_calloc(1,sizeof*h);if(!h)return SDL_OutOfMemory();this->hidden=h;if(this->spec.channels>2)this->spec.channels=2;this->spec.format=AUDIO_F32SYS;h->ch=this->spec.channels;h->cap=CAP;h->buf=SDL_calloc(CAP*h->ch,4);if(!h->buf)return SDL_OutOfMemory();
    int r=F_Audio(h);if(r<=0)return SDL_SetError("no audio");this->spec.freq=h->rate=r;SDL_CalculateAudioSpec(&this->spec);h->want=this->spec.samples+r/18;h->dev=this;h->next=list;list=h;return 0;}
static SDL_bool N9_Init(SDL_AudioDriverImpl*i){i->OpenDevice=N9_Open;i->CloseDevice=N9_Close;i->LockDevice=N9_Lock;i->UnlockDevice=N9_Unlock;i->OnlyHasDefaultOutputDevice=SDL_TRUE;i->ProvidesOwnCallbackThread=SDL_TRUE;return SDL_TRUE;}
AudioBootStrap DUMMYAUDIO_bootstrap={"neo9","neo9 audio",N9_Init,SDL_FALSE};
