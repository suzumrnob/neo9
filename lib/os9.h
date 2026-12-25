// neo9 のプログラム用の見出し (標準の stdio.h などは一緒に入る)。システムコールの名前は OS-9 と同じ
#ifndef OS9_H
#define OS9_H
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <math.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64;
#define SYS(n) __attribute__((import_module("os9"),import_name(n)))
#define EXPORT(n) __attribute__((export_name(n)))
// 戻り値は 0 以上なら成功、負ならエラー番号にマイナスを付けたもの
SYS("I$Open") int I_Open(const char*name,int mode);            // mode: 1 読む 2 書く 4 実行ディレクトリ 128 ディレクトリ
SYS("I$Create") int I_Create(const char*name,int mode,int attr); // attr に 0x100 を足すと、あれば空にして使う
SYS("I$Close") int I_Close(int path);
SYS("I$Dup") int I_Dup(int path);
SYS("I$Read") int I_Read(int path,void*buf,int n);
SYS("I$ReadLn") int I_ReadLn(int path,void*buf,int n);
SYS("I$Write") int I_Write(int path,const void*buf,int n);
SYS("I$WritLn") int I_WritLn(int path,const void*buf,int n);
SYS("I$Seek") double I_Seek(int path,double pos,int from);     // from: 0 始め 1 今の所 2 終わり
SYS("I$Delete") int I_Delete(const char*name,int mode);
SYS("I$MakDir") int I_MakDir(const char*name);
SYS("I$ChgDir") int I_ChgDir(const char*name,int mode);        // mode 4 で実行ディレクトリ
SYS("I$GetStt") int I_GetStt(int path,int code,void*buf);
SYS("I$SetStt") int I_SetStt(int path,int code,int value);
SYS("I$Stat") int I_Stat(const char*name,int mode,void*buf);
SYS("I$Attr") int I_Attr(const char*name,int attr);
SYS("I$Rename") int I_Rename(const char*from,const char*to);
SYS("I$Pipe") int I_Pipe(int*rw);
SYS("F$Fork") int F_Fork(const char*mod,const char*param,int plen,int kbytes);
SYS("F$Chain") int F_Chain(const char*mod,const char*param,int plen,int kbytes);
SYS("F$Wait") int F_Wait(int*status);
SYS("F$Exit") __attribute__((noreturn)) void F_Exit(int status);
SYS("F$Send") int F_Send(int pid,int sig);
SYS("F$Icpt") int F_Icpt(void(*handler)(int));
SYS("F$Sleep") int F_Sleep(double ms);                          // 0 ならシグナルが来るまで
SYS("F$ID") int F_ID(void);
SYS("F$SPrior") int F_SPrior(int pid,int prio);
SYS("F$Time") double F_Time(void);                              // 1970 年からのミリ秒 (UTC)
SYS("F$Tick") double F_Tick(void);                              // 細かい時計 (ミリ秒)
SYS("F$TZ") int F_TZ(void);                                     // 時差 (分)
SYS("F$Parm") int F_Parm(char*buf,int max);
SYS("F$Tid") int F_Tid(void);                                   // 自分のスレッドの番号 (main では F_ID と同じ)
SYS("F$Cores") int F_Cores(void);                               // このコンピューターのコアの数
SYS("F$GPrDsc") int F_GPrDsc(int pid,void*buf);                 // Prdsc に入る。lead はスレッドの親の番号 (普通のプロセスは 0)
SYS("F$GModDr") int F_GModDr(void*buf,int max);
SYS("F$GInfo") int F_GInfo(void*buf);
SYS("F$Link") int F_Link(const char*mod);                       // 副プログラムのモジュールをつなぐ (なければ読み込む)
SYS("F$Load") int F_Load(const char*file);
SYS("F$UnLink") int F_UnLink(int mod);
SYS("F$UnLoad") int F_UnLoad(const char*name);
SYS("F$Entry") int F_Entry(int mod,const char*func);            // つないだモジュールの関数のポインター
SYS("F$Call") int F_Call(int func,const char*sig,void*args);     // 関数のポインターを、型を文字で渡して呼ぶ (proc.js)
SYS("F$Pkg") int F_Pkg(const char*name);                         // 追加の道具を取り寄せてディスクに入れる
SYS("F$PC") int F_PC(int op,int a,void*buf,int n);               // パソコンのプログラム (pc.js、cmds/pc.c)
SYS("F$CRC") u32 F_CRC(const void*p,int n);
SYS("F$CpyMem") int F_CpyMem(int pid,u32 from,int n,void*to);   // pid 0 はシステム、-1-k はモジュール k の中
typedef struct{u32 attr,links,nseg,fd;double size,mtime,ctime;}Stat;
typedef struct{char name[56];u32 fd,rsv;}Dirent;
typedef struct{u32 state,ppid,mod,fut,wait,sig,icpt,status,prio,cwd,cxd,xa,xl,plen,mem,lead;double t0,cpu;u32 sigt,worker,calls;char name[32];u16 path[32];char cwds[256],cxds[256];}Prdsc;
typedef struct{u32 used,ptr,size,link,type,attr,ed,crc,mem;char name[32];}Moddr;
typedef struct{u32 blocks,free,bsz,heapfree,heap,kpages,idle,rsv;char name[32];}Sysinfo;
typedef struct{u32 type,obj,cols,rows,echo;}Opt;
enum{SS_Opt=0,SS_Ready=1,SS_Size=2,SS_EOF=6,SS_FD=15,SS_Attr=28,SS_Fg=64,SS_Hist=65};
enum{S_Kill=0,S_Wake=1,S_Abort=2,S_Intrpt=3};
enum{E_PthFul=200,E_BPNum=201,E_BMode=203,E_BMID=205,E_MemFul=207,E_UnkSvc=208,E_EOF=211,E_FNA=214,E_BPNam=215,E_PNNF=216,E_CEF=218,E_MNF=221,E_IPrcID=224,E_NoChld=226,E_BTyp=249,E_Signal=255};
// ----- neo9 の小道具 -----
const char*errmsg(int e);                                       // エラー番号の名前
const char*errhint(int e);                                      // その日本語の説明 (/h0/SYS/errmsg)。なければ空
__attribute__((noreturn)) void die(int e,const char*what);                      // 「ERROR #216 - ...」を出して終わる
typedef struct{int y,mo,d,h,mi,s,wd;}Tm;void timeof(double ms,Tm*t);
int chainsh(int n,char**w);                                      // 語の並びをシェルの命令として、このプロセスと入れ替わって動かす。語が 1 つなら 1 行の命令として読む
int dwidth(const char*s);                                       // 画面での幅 (全角は 2)
int mkmod(const u8*wasm,u32 n,const char*name,int type,int ed,u8**out); // 普通の wasm にモジュールの見出しを付ける
#ifdef __cplusplus
}
#endif
#endif
