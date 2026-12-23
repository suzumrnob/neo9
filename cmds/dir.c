// dir [-e] [-x] [ディレクトリ...]: 中身の一覧。-e くわしく、-x 実行ディレクトリ
#include "os9.h"
static int cmp(const void*a,const void*b){const Dirent*x=a,*y=b;return strcasecmp(x->name,y->name);}
static int one(const char*d,int e,int x){int f=I_Open(d,129|(x?4:0));if(f<0)die(f,d);Stat s;I_GetStt(f,SS_FD,&s);int n=s.size/64,k=0;Dirent*v=malloc(n*64+64);n=I_Read(f,v,n*64)/64;I_Close(f);for(int i=0;i<n;i++)if(v[i].fd&&v[i].name[0]!='.')v[k++]=v[i];qsort(v,k,64,cmp);
Opt o={0};int tty=I_GetStt(1,SS_Opt,&o)>=0&&o.type==3;Tm t;timeof(F_Time(),&t);int w=0;for(int i=0;i<k;i++){int q=dwidth(v[i].name);if(q>w)w=q;}w+=2;int col=tty?(int)o.cols/w:1;if(col<1)col=1;if(e)printf("Modified          Attr      Seg      Size Name\n");double tot=0;
int rows=(k+col-1)/col;for(int q=0;q<(e?k:rows*col);q++){int i=e?q:q/col+q%col*rows;if(!e&&i>=k){if(q%col==col-1)putchar(10);continue;}char p[400];snprintf(p,400,"%s/%s",d,v[i].name);I_Stat(p,x?4:1,&s);const char*c=!tty?"":s.attr&128?"\x1b[94m":s.attr&4?"\x1b[92m":"",*z=tty?"\x1b[0m":"";
if(e){timeof(s.mtime,&t);char a[9];for(int b=0;b<8;b++)a[b]=s.attr>>(7-b)&1?"dsewrewr"[b]:'-';a[8]=0;printf("%04d/%02d/%02d %02d:%02d  %s %3d %9.0f %s%s%s\n",t.y,t.mo,t.d,t.h,t.mi,a,s.nseg,s.size,c,v[i].name,z);tot+=s.size;}
else{int end=q%col==col-1;printf("%s%s%s",c,v[i].name,z);if(end)putchar(10);else for(int g=w-dwidth(v[i].name);g-->0;)putchar(32);}}
if(e)printf("%d files, %.0f bytes\n",k,tot);free(v);return 0;}
int main(int ac,char**av){int e=0,x=0,n=0;for(int i=1;i<ac;i++)if(av[i][0]=='-'){if(strchr(av[i],'e'))e=1;if(strchr(av[i],'x'))x=1;}for(int i=1;i<ac;i++)if(av[i][0]!='-'){n++;if(ac>2)printf("%s:\n",av[i]);one(av[i],e,x);}if(!n)one(".",e,x);return 0;}
