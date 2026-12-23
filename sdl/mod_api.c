/* モジュール SDL2 の入口: 関数の表を渡す。並びは SDL_dynapi_procs.h のとおり (stub.c と同じ) */
#include "SDL_internal.h"
#include "SDL.h"
#include "SDL_syswm.h"
#include "SDL_vulkan.h"
#define SDL_DYNAPI_PROC(rc,fn,params,args,ret) rc(SDLCALL*fn)params;
static struct{
#include "dynapi/SDL_dynapi_procs.h"
}A;
#undef SDL_DYNAPI_PROC
__attribute__((export_name("api"))) void*n9_api(void){
#define SDL_DYNAPI_PROC(rc,fn,params,args,ret) A.fn=fn;
#include "dynapi/SDL_dynapi_procs.h"
return&A;}
