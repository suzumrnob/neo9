// atdate: その日だけ命令を動かす。startup に書いておくと、その日に起動したときだけ動く
//   atdate 12/25 fly santa             12 月 25 日
//   atdate 12/24-12/26 命令            その間 (年をまたいでもよい)
//   atdate sat,sun 命令                土曜と日曜
//   atdate */1 命令                    毎月 1 日     (12/* なら 12 月の間)
//   atdate -not 12/25 命令             その日でなければ
//   atdate -d 12/25 ...                今日を 12/25 と思って試す
#include "os9.h"
static Tm now;
static int wday(int y,int m,int d){static const int t[]={0,3,2,5,0,3,5,1,4,6,2,4};if(m<3)y--;return(y+y/4-y/100+y/400+t[m-1]+d)%7;}
static void bad(const char*s,const char*why){fprintf(stderr,"atdate: 日付が読めません: %s%s\n  12/25  2026/12/25  12/24-12/26  sat,sun  */1 (毎月 1 日) のように書いてください\n",s,why);exit(1);}
static int days(int m){return m==2?29:m==4||m==6||m==9||m==11?30:31;}
static int same3(const char*s,const char*e){for(int i=0;i<3;i++)if(tolower(s[i])!=e[i])return 0;return 1;}
static int week(const char*s,int n){static const char*E[]={"sun","mon","tue","wed","thu","fri","sat"},*J[]={"日","月","火","水","木","金","土"};for(int i=0;i<7;i++)if(n==3&&same3(s,E[i])||n==3&&!strncmp(s,J[i],3))return i;return-1;}
// 年/月/日 か 月/日。* は何でもよい (-1)
static void date(const char*all,const char*s,int n,int*v){int k=0,p[3];const char*e=s+n;while(s<e){if(k==3)bad(all,"");if(*s=='*'){p[k++]=-1;s++;}else{if(!isdigit(*s))bad(all,"");int x=0;while(s<e&&isdigit(*s)&&x<100000)x=x*10+*s++-'0';p[k++]=x;}if(s<e){if(*s!='/'||s+1==e)bad(all,"");s++;}}if(k<2)bad(all,"");v[0]=k==3?p[0]:-1;v[1]=p[k-2];v[2]=p[k-1];if(v[1]!=-1&&(v[1]<1||v[1]>12))bad(all," (月は 1 から 12 です)");if(v[2]!=-1&&(v[2]<1||v[2]>days(v[1]==-1?1:v[1])))bad(all," (その月に、その日はありません)");}
static int one(const char*all,const char*s,int n){const char*h=0;for(int i=n;i-->0;)if(s[i]=='-')h=s+i;int a=h?h-s:n,b=h?n-a-1:0;int w=week(s,a);
  if(w>=0){if(!h)return now.wd==w;int z=week(h+1,b);if(z<0)bad(all,"");return w<=z?now.wd>=w&&now.wd<=z:now.wd>=w||now.wd<=z;}
  int p[3],q[3];date(all,s,a,p);if(!h)return(p[0]==-1||p[0]==now.y)&&(p[1]==-1||p[1]==now.mo)&&(p[2]==-1||p[2]==now.d);
  date(all,h+1,b,q);if(p[1]==-1||p[2]==-1||q[1]==-1||q[2]==-1||(p[0]==-1)!=(q[0]==-1))bad(all," (間の書き方に * は使えません。年は両方に書くか、両方省いてください)");
  int y=p[0]!=-1,t=(y?now.y*10000:0)+now.mo*100+now.d,f=(y?p[0]*10000:0)+p[1]*100+p[2],g=(y?q[0]*10000:0)+q[1]*100+q[2];if(y&&f>g)bad(all," (始めと終わりが逆です)");return f<=g?t>=f&&t<=g:t>=f||t<=g;}
int main(int ac,char**av){int i=1,not=0;timeof(F_Time(),&now);
  for(;i<ac&&av[i][0]=='-';i++){if(!strcmp(av[i],"-not"))not=1;else if(!strcmp(av[i],"-d")&&i+1<ac){int v[3];i++;date(av[i],av[i],strlen(av[i]),v);if(v[1]==-1||v[2]==-1)bad(av[i],"");if(v[0]!=-1)now.y=v[0];now.mo=v[1];now.d=v[2];now.wd=wday(now.y,now.mo,now.d);}else{fprintf(stderr,"atdate: %s という指定はありません。使えるのは -not と -d です\n",av[i]);return 1;}}
  if(ac-i==1){fprintf(stderr,"atdate: %s のあとに、動かす命令を書いてください。例: atdate %s fly santa\n",av[i],av[i]);return 1;}
  if(ac-i<2){puts("atdate [-not] 日付 命令...   その日だけ、命令を動かします\n  atdate 12/25 fly santa\n  日付は 12/25  2026/12/25  12/24-12/26  sat,sun  */1 (毎月 1 日)。くわしくは help atdate");return 0;}
  int hit=0;for(const char*s=av[i];;){const char*e=s;while(*e&&*e!=',')e++;if(e==s)bad(av[i],"");if(one(av[i],s,e-s))hit=1;if(!*e)break;s=e+1;}
  if(hit==not)return 0;die(chainsh(ac-i-1,av+i+1),"shell");}
