/* SDL から使う neo9 のシステムコール */
#ifndef NEO9_H
#define NEO9_H
#include <stdint.h>
#define SYS(n) __attribute__((import_module("os9"),import_name(n)))
SYS("I$Open") int I_Open(const char*,int);SYS("I$Create") int I_Create(const char*,int,int);SYS("I$Close") int I_Close(int);SYS("I$Read") int I_Read(int,void*,int);SYS("I$Write") int I_Write(int,const void*,int);SYS("I$Seek") double I_Seek(int,double,int);SYS("I$MakDir") int I_MakDir(const char*);
SYS("F$Tick") double F_Tick(void);SYS("F$Sleep") int F_Sleep(double);SYS("F$ID") int F_ID(void);SYS("F$Exit") void F_Exit(int);SYS("F$Link") int F_Link(const char*);SYS("F$UnLink") int F_UnLink(int);SYS("F$Entry") int F_Entry(int,const char*);
SYS("F$Win") int F_Win(void*);SYS("F$WinCtl") int F_WinCtl(void*,int op,int a);SYS("F$Audio") int F_Audio(void*);
enum{WC_CLOSE=1,WC_TITLE,WC_SIZE,WC_CURSOR,WC_LOCK,WC_FULL,WC_RESIZABLE,WC_SCREEN,WC_CLIP,WC_MSG,WC_TEXT,WC_ICON,WC_PAD};
typedef struct{int type,a,b,c;}N9Event;
/* 画面のスレッドと分け合う場所。mods/gfx.c の W と同じ並び */
typedef struct{int ver,w,h,mode,dirty;uint32_t*back,*buf[3];int ready,frame,closed,mx,my,mb,head,tail,keepopen;const char*title;uint32_t hit[8];int rsv[5];uint32_t keys[8];N9Event ev[256];}N9Win;
int NEO9_Threaded(void);void NEO9_AudioPump(void);void NEO9_TimerPump(void);void NEO9_VSync(void);
#endif
