// every: 命令を、毎回か、間をあけて動かす。startup に書いておくと、起動のたびに確かめる
//   every fly -next           呼ばれるたび
//   every day 命令            1 日に 1 回 (その日の初めの起動)
//   every week 命令  every month 命令    週 (月曜から) に 1 回、月に 1 回
//   every 3 命令              3 回に 1 回
#include "os9.h"
#define BOOK "/h0/SYS/every.last"             // 1 行に 1 つ: 前に動かした時 <タブ> 間と命令
static char book[32768];
int main(int ac,char**av){
  if(ac<2){puts("every [day|week|month|回数] 命令...   間をあけて命令を動かします\n  every fly -next      起動のたび (startup に書いたとき)\n  every day date       1 日に 1 回\n  every 3 fly geese    3 回に 1 回。くわしくは help every");return 0;}
  Tm t;timeof(F_Time(),&t);int i=2,cnt=0;long key=0;char*w=av[1];
  // 1970 年 1 月 1 日からの日数 (暦の日で数える)
  int y=t.mo<=2?t.y-1:t.y,m=(t.mo+9)%12;long day=365L*y+y/4-y/100+y/400+(m*306+5)/10+t.d-1-719468;
  if(!strcasecmp(w,"day"))key=day;else if(!strcasecmp(w,"week"))key=(day+3)/7;else if(!strcasecmp(w,"month"))key=t.y*12L+t.mo;
  else{char*e;cnt=strtol(w,&e,10);if(*e||e==w){cnt=0;i=1;}else if(cnt<1){fprintf(stderr,"every: 回数は 1 以上にしてください: %s\n",w);return 1;}}
  if(i>=ac){fprintf(stderr,"every: %s のあとに、動かす命令を書いてください。例: every %s fly -next\n",w,w);return 1;}
  if(i==2){char id[1024];int n=0;for(int k=1;k<ac&&n<1000;k++)n+=snprintf(id+n,1024-n,"%s%s",k>1?" ":"",av[k]);id[n<1023?n:1023]=0;for(char*p=id;*p;p++)if(*p==10||*p==9)*p=' ';
    int f=I_Open(BOOK,1),r=0;if(f>=0){r=I_Read(f,book,sizeof book-1200);I_Close(f);}book[r>0?r:0]=0;
    char*at=0,*end=0;long was=0;for(char*p=book;*p;){char*q=strchr(p,10);if(!q)q=p+strlen(p);char*b=p;while(b<q&&*b!=9)b++;if(b==q)b=0;if(b&&q-b-1==(long)strlen(id)&&!memcmp(b+1,id,q-b-1)){at=p;end=*q?q+1:q;was=strtol(p,0,10);break;}p=*q?q+1:q;}
    int go;long now;if(cnt){go=was%cnt==0;now=(was+1)%cnt;}else{go=!at||was!=key;now=key;}
    if(at)memmove(at,end,strlen(end)+1);snprintf(book+strlen(book),1200,"%ld\t%s\n",now,id);
    if(go||cnt){I_Delete(BOOK,0);f=I_Create(BOOK,2,0x0b);if(f<0)die(f,BOOK);I_Write(f,book,strlen(book));I_Close(f);}
    if(!go)return 0;}
  die(chainsh(ac-i,av+i),"shell");}
