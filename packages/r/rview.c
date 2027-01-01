// rview: 標準入力 (または名前を付けたファイル) の絵を窓に出す。Esc か q か × で閉じる
#include <gfx.h>
#include <stdio.h>
#include <stdlib.h>
#include <os9.h>
static char b[65536];
int main(int ac,char**av){
    char t[64];int del=ac>2;const char*f=ac>1?av[ac-1]:t;
    if(ac<2){snprintf(t,sizeof t,"/h0/rview%d.png",F_ID());FILE*o=fopen(t,"wb");if(!o){perror(t);return 1;}size_t n,k=0;while((n=fread(b,1,sizeof b,stdin))>0)k+=fwrite(b,1,n,o);fclose(o);if(!k){remove(t);fputs("rview: 絵が届きませんでした\n",stderr);return 1;}}
    gfx_open("R のグラフ",600,450);int g=gfx_load(f);if(ac<2||del)remove(f);
    if(g<=0){gfx_close();fputs("rview: 絵として読めませんでした\n",stderr);return 1;}
    double s=600.0/gfx_imgw(g);gfx_clear(0xffffff);gfx_sprite(g,300,225,s,0);gfx_flip();
    GEvent e;for(;;){gfx_wait(&e);if(e.type==EV_KEY&&(e.a==K_ESC||e.a=='Q'))break;}
    gfx_close();return 0;
}
