// C コンパイラーと WASI の試験: node test/cc.test.mjs
import {boot,cmd,ready,sleep} from './h.mjs';
let ok=0,ng=0;const m=boot();const T=async(c,want,max=60000)=>{const r=await cmd(m,c,max);const p=want instanceof RegExp?want.test(r):typeof want==='function'?want(r):r===want;if(p)ok++;else{ng++;console.log('NG:',c,'\n  want',String(want),'\n  got ',JSON.stringify(r.slice(-700)));}return r;};const A=(n,v)=>{if(v)ok++;else{ng++;console.log('NG:',n);}};
const put=(n,s)=>m.put('/h0/USER/'+n,new TextEncoder().encode(s));
await ready(m);await T('chd /h0/USER','');
for(const[f,w]of[['hello.c',/こんにちは、neo9/],['primes.c',/5761455 個/],['parallel.c',/pi = 3\.14159265/],['words.cc',/\d+ +if\n(?:[\s\S]*\n)?\d+ +int/],['simd.c',/SIMD \d+ ms/],['speed.c',/mainloop/]]){await T('cc /h0/SAMPLES/'+f,'');await T(f.replace(/\..*/,''),w);}
await T('hello "a b" c',/引数 1: a b\n引数 2: c/);
await T('cc -sub /h0/SAMPLES/curve.c; plot curve -8 8',/矩形波[\s\S]*[⠁-⣿]/);await T('ident curve',/Subroutine/);
A('準備運動',WebAssembly.Module.exports(new WebAssembly.Module(m.get('/h0/USER/speed'))).some(e=>e.name==='__n9warm'));
// まちがい
put('e.c','int main(){return x;}\n');await T('cc e.c',/e\.c:1:19: error: use of undeclared identifier 'x'/);await T('(cc e.c; echo NO)',r=>!/^NO/m.test(r));put('u.c','int nai();int main(){return nai();}\n');await T('cc u.c',/undefined symbol: nai/);await T('dir /h0/TMP','');await T('cc none.c',/ERROR #216/);
// いくつかのファイル
put('a.c','#include <stdio.h>\nint two();int main(){printf("%d\\n",two());return 0;}\n');put('b.c','int two(){return N;}\n');await T('cc a.c b.c -DN=22 -o ab; ab','22');await T('cc -c b.c -DN=33; cc a.c b.o -o ab; ab','33');await T('cc -S b.c -DN=1; grep two b.s',/two/);
// 標準ライブラリー
put('l.c',`#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <errno.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <setjmp.h>
#include <time.h>
#include <stdint.h>
jmp_buf j;static void f(int n){if(!n)longjmp(j,7);f(n-1);}
int main(int c,char**v){printf("%s|%5.2f|%-6d|%llx|%g|%a\\n","s",3.14159,42,0x123456789abcdefULL,1e-10,1.5);printf("%.10f %.10f %.10f\\n",sin(1),exp(2),pow(2,.5));
FILE*p=fopen("t.txt","w");fprintf(p,"abc\\ndef\\n");fclose(p);p=fopen("t.txt","a");fputs("ghi\\n",p);fclose(p);p=fopen("t.txt","r+");char b[64];fseek(p,4,SEEK_SET);fgets(b,64,p);printf("%s",b);fseek(p,0,SEEK_SET);fputs("X",p);fseek(p,0,SEEK_END);printf("%ld\\n",ftell(p));fclose(p);struct stat s;stat("t.txt",&s);printf("%d %d\\n",(int)s.st_size,S_ISREG(s.st_mode));
printf("%d %d\\n",mkdir("dd",0777),mkdir("dd",0777));perror("mkdir");fclose(fopen("dd/q","w"));DIR*d=opendir("dd");struct dirent*e;while((e=readdir(d)))if(e->d_name[0]!='.')printf("[%s]",e->d_name);closedir(d);printf(" %d %d",rmdir("dd"),errno==ENOTEMPTY);printf(" %d %d %d\\n",rename("dd/q","r.txt"),rmdir("dd"),access("r.txt",0));printf("%d %d\\n",remove("r.txt"),fopen("r.txt","r")==0);
int k=setjmp(j);if(!k)f(10);printf("jmp %d\\n",k);char*q=malloc(200<<20);memset(q,1,200<<20);printf("%d\\n",q[199<<20]);free(q);time_t t=time(0);printf("%d\\n",gmtime(&t)->tm_year>=126);struct timespec w={0,50000000};clock_t a=clock();nanosleep(&w,0);printf("%d %d\\n",isatty(1),isatty(0));
p=fopen("/h0/DEFS/os9.h","r");printf("%d\\n",p!=0);p=fopen("/dev/null","w");printf("%d\\n",fputs("x",p)>=0);return c>1?atoi(v[1]):0;}
`);await T('cc l.c -lwasi-emulated-process-clocks -D_WASI_EMULATED_PROCESS_CLOCKS',r=>!/rror/.test(r));
await T('l','s| 3.14|42    |123456789abcdef|1e-10|0x1.8p+0\n0.8414709848 7.3890560989 1.4142135624\ndef\n12\n12 1\n0 -1\nmkdir: File exists\n[q] -1 1 0 0 0\n0 1\njmp 7\n1\n1\n1 1\n1\n1');await T('l 3',/\n1\nERROR #3 \(プログラムが 3 を返して[^\n]*$/);await T('l ! count',/bytes/);
put('i.c','#include <stdio.h>\nint main(){int a,b;while(scanf("%d%d",&a,&b)==2)printf("%d\\n",a+b);return 0;}\n');await T('(echo 3 4; echo 5 6) ! (cc i.c; i)','7\n11');
put('x.c','#include <os9.h>\nint main(){int f=I_Open("a.c",1);char b[99];int n=I_ReadLn(f,b,99);I_Write(1,b,n);printf("%d %s\\n",F_ID()>1,errmsg(216));volatile int*p=(int*)-4;return *p;}\n');await T('cc x.c; x',/#include <stdio\.h>\n1 Path Name Not Found\nx: memory access out of bounds\nERROR #102 - Memory Fault/);
put('so.c','int f(volatile int*p){volatile int a[1000];a[0]=p?*p:0;return f(a)+a[0];}int main(){return f(0);}\n');await T('cc so.c -O0; so',/ERROR #10[26]/);put('cd.c','#include <stdio.h>\n#include <unistd.h>\nint main(){char b[99];puts(getcwd(b,99));printf("%d",chdir("/h0/SAMPLES"));puts(getcwd(b,99));printf("%d\\n",fopen("hello.c","r")!=0);return 0;}\n');await T('cc cd.c -o cdt; cdt','/h0/USER\n0/h0/SAMPLES\n1');put('dz.c','int main(int c,char**v){volatile int z=0;return c/z;}\n');await T('cc dz.c; dz',/ERROR #105 - Divide by Zero/);
put('lp.c','int main(){volatile int x=0;for(;;)x++;}\n');await T('cc lp.c','');m.key(0,'lp\r');await sleep(200);m.key(0,'\x03');A('Ctrl+C',await ready(m,0,3000));m.key(0,'cc /h0/SAMPLES/words.cc -o w2\r');await sleep(300);m.key(0,'\x03');A('Ctrl+C で cc',await ready(m,0,3000));await T('cc a.c b.c -DN=5 -o ab; ab','5');
// neo9 の命令を neo9 の中で作り直す
for(const f of m.list('/h0/SOURCE').map(f=>f.name)){const sub=/^f(sin|wave|bell)\.c$/.test(f);const r=await cmd(m,`cc ${sub?'-sub ':''}/h0/SOURCE/${f} -o n9${f.slice(0,-2)}`,60000);A('作り直し '+f+' '+r.slice(-300),r==='');}
await T('n9dir -e',/files/);await T('n9echo a b ! n9sort ! n9count',/1 lines/);await T('n9shell -c "echo x ! list"','x');await T('n9cc hello.c; echo ok',/ok/);await T('n9plot n9fwave',/4x/);
console.log(`${ok} 成功, ${ng} 失敗`);m.stop();process.exit(ng?1:0);
