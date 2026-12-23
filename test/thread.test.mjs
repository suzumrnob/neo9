// スレッドの試験: node test/thread.test.mjs
import {boot,cmd,ready,sleep} from './h.mjs';
let ok=0,ng=0;const m=boot();const A=(n,v,x='')=>{if(v)ok++;else{ng++;console.log('NG:',n,x);}};
const T=async(c,want,max=30000)=>{const r=await cmd(m,c,max);A(c,want instanceof RegExp?want.test(r):typeof want==='function'?want(r):r===want,`\n  want ${want}\n  got  ${JSON.stringify(r.slice(-600))}`);return r;};
const put=(n,s)=>m.put('/h0/USER/'+n,new TextEncoder().encode(s)),live=()=>m.procs().map(p=>p.pid+':'+p.name).join(' ');
const C=async(n,src,want,{f='-pthread',x='c',max}={})=>{put(`${n}.${x}`,src);const r=await cmd(m,`cc ${n}.${x} ${f}`,60000);A(n+' コンパイル',r==='',r.slice(-600));if(want!==undefined)return T(n,want,max);};
const H='#include <pthread.h>\n#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n#include <unistd.h>\n#include <os9.h>\n';
await ready(m);await T('chd /h0/USER','');
// 基本: 作る、待つ、戻り値、鍵、スレッドごとの変数
await C('t1',H+`static pthread_mutex_t mu=PTHREAD_MUTEX_INITIALIZER;static int n;static _Thread_local int mine=7;
static void*f(void*a){for(int i=0;i<20000;i++){pthread_mutex_lock(&mu);n++;pthread_mutex_unlock(&mu);}mine+=(int)a;return(void*)(mine*10);}
int main(){pthread_t t[8];int s=0;for(int i=0;i<8;i++)if(pthread_create(&t[i],0,f,(void*)i))return 1;for(int i=0;i<8;i++){void*r;pthread_join(t[i],&r);s+=(int)r;}printf("%d %d %d\\n",n,s,mine);return 0;}`,'160000 840 7');
// 条件変数、バリアー、key、once
await C('t2',H+`static pthread_mutex_t mu=PTHREAD_MUTEX_INITIALIZER;static pthread_cond_t cv=PTHREAD_COND_INITIALIZER;static pthread_barrier_t b;static pthread_once_t on=PTHREAD_ONCE_INIT;static pthread_key_t k;static int q[4],h,t,done,sum,once,bad,gone;
static void o(){once++;}static void dt(void*p){__sync_fetch_and_add(&gone,(int)p);}
static void*w(void*a){pthread_once(&on,o);pthread_setspecific(k,(void*)1);for(;;){pthread_mutex_lock(&mu);while(h==t&&!done)pthread_cond_wait(&cv,&mu);if(h==t){pthread_mutex_unlock(&mu);break;}sum+=q[h++&3];pthread_cond_broadcast(&cv);pthread_mutex_unlock(&mu);}static int in;for(int r=0;r<200;r++){__sync_fetch_and_add(&in,1);pthread_barrier_wait(&b);if(in!=4*(r+1))bad++;pthread_barrier_wait(&b);}return 0;}
int main(){pthread_t x[4];pthread_key_create(&k,dt);pthread_barrier_init(&b,0,4);for(int i=0;i<4;i++)pthread_create(x+i,0,w,0);for(int i=1;i<=1000;i++){pthread_mutex_lock(&mu);while(t-h==4)pthread_cond_wait(&cv,&mu);q[t++&3]=i;pthread_cond_broadcast(&cv);pthread_mutex_unlock(&mu);}pthread_mutex_lock(&mu);done=1;pthread_cond_broadcast(&cv);pthread_mutex_unlock(&mu);for(int i=0;i<4;i++)pthread_join(x[i],0);printf("%d %d %d %d\\n",sum,once,bad,gone);}`,'500500 1 0 4');
// メモリーの確保を同時に。親が増やしたメモリーを子が読み書きする
await C('t3',H+`static void*f(void*a){unsigned s=(int)a+1;for(int i=0;i<4000;i++){s=s*1103515245+12345;int n=(s>>16)%3000+1;unsigned char*p=malloc(n);memset(p,s,n);for(int k=0;k<n;k+=97)if(p[k]!=(unsigned char)s)return(void*)1;if(i%50==0){p=realloc(p,200000);if(p[0]!=(unsigned char)s)return(void*)1;}free(p);}char*big=malloc(8<<20);sprintf(big+(7<<20),"%d",(int)a);printf("%s",big+(7<<20));return 0;}
int main(){pthread_t t[6];int bad=0;for(int i=0;i<6;i++)pthread_create(t+i,0,f,(void*)i);for(int i=0;i<6;i++){void*r;pthread_join(t[i],&r);bad+=(int)r;}printf(" bad %d\\n",bad);}`,r=>{const[a,b]=r.split(' bad ');return[...a].sort().join('')==='012345'&&b==='0';});
// パスは親と同じ。追記、fork、作業ディレクトリ、番号
await C('t4',H+`static FILE*g;static void*f(void*a){fprintf(g,"thread\\n");fflush(g);FILE*n=fopen("t4b.txt","w");fputs("made\\n",n);fclose(n);int p=F_Fork("echo","child",5,0);return(void*)p;}
int main(){FILE*z=fopen("t4.txt","w");fputs("first\\n",z);fclose(z);g=fopen("t4.txt","a");pthread_t t;void*r;pthread_create(&t,0,f,0);pthread_join(t,&r);fputs("main\\n",g);fclose(g);int st=-1,c=F_Wait(&st);printf("%d %d %d\\n",c==(int)r,st,F_Wait(0));z=fopen("t4.txt","r");char b[99];while(fgets(b,99,z))fputs(b,stdout);z=fopen("t4b.txt","r");fputs(fgets(b,99,z),stdout);}`,'child\n1 0 -226\nfirst\nthread\nmain\nmade');
// 一覧に並ぶ
await C('t5',H+`static void*f(void*a){F_Sleep(700);return 0;}int main(){pthread_t t[2];for(int i=0;i<2;i++)pthread_create(t+i,0,f,0);F_Sleep(100);system("procs");for(int i=0;i<2;i++)pthread_join(t[i],0);}`,r=>(r.match(/t5 \(スレッド\)/g)||[]).length===2);
// 終わり方: スレッドから exit、計算中のスレッドを残して main が戻る、まちがい、Ctrl+C、kill
await C('e1',H+`static void*f(void*a){F_Sleep(50);printf("bye");exit(5);}int main(){pthread_t t;pthread_create(&t,0,f,0);for(volatile int i=0;;)i++;}`,/bye[\s\S]*#5/);
await C('e2',H+`static volatile int z;static void*f(void*a){for(;;)z++;}int main(){pthread_t t;for(int i=0;i<4;i++)pthread_create(&t,0,f,0);F_Sleep(50);puts("done");return 0;}`,'done');
A('残らない',live()==='1:shell',live());
await C('e3',H+`static void*f(void*a){F_Sleep(50);*(volatile int*)0xfffffff0u=1;return 0;}int main(){pthread_t t;pthread_create(&t,0,f,0);pthread_join(t,0);puts("NO");}`,r=>/スレッド \d+: .*(bounds|memory)/i.test(r)&&!/NO/.test(r));
await C('e4',H+`static volatile int z;static void*f(void*a){for(;;)z++;}int main(){pthread_t t[4];for(int i=0;i<4;i++)pthread_create(t+i,0,f,0);puts("go");pthread_join(t[0],0);puts("NO");}`);
m.key(0,'e4\r');await sleep(500);m.key(0,'\x03');A('Ctrl+C',await ready(m,0,3000)&&live()==='1:shell',live());A('Ctrl+C のあと',!/\nNO/.test(m.text(0)));
m.key(0,'e4&\r');await sleep(600);{const l=m.procs().filter(p=>p.name==='e4');A('裏で 5 つ',l.length===5,live());await T(`kill ${l.at(-1).pid}`,/^/);await sleep(700);await T('echo x',/done/);A('スレッドを kill すると全部終わる',live()==='1:shell',live());}
await T('echo ok','ok');
{const t=process.cpuUsage(),z=Date.now();await sleep(1000);const u=process.cpuUsage(t),k=(u.user+u.system)/1000/(Date.now()-z);A('止めたスレッドが回り続けていない',k<.5,k);console.log('休みの間の CPU',k.toFixed(2));}
// たくさん: 作っては終わる、上限を超えると EAGAIN、片付いたらまた作れる
await C('m1',H+`static void*f(void*a){return a;}static volatile int go;static void*w(void*a){while(!go)F_Sleep(5);return 0;}int main(){int s=0;for(int r=0;r<40;r++){pthread_t t[8];for(int i=0;i<8;i++)if(pthread_create(t+i,0,f,(void*)1)){puts("NG");return 1;}for(int i=0;i<8;i++){void*x;pthread_join(t[i],&x);s+=(int)x;}}pthread_t t[80];int n=0,e=0;for(;n<80;n++){e=pthread_create(t+n,0,w,0);if(e)break;}go=1;for(int i=0;i<n;i++)pthread_join(t[i],0);printf("%d %d %d\\n",s,n>=48&&n<60,e==6);}`,'320 1 1',{max:60000});
// 切り離したスレッドと、C11
await C('d1',H+`#include <threads.h>\n#include <semaphore.h>\nstatic sem_t s;static void*f(void*a){sem_post(&s);return 0;}static int g(void*a){return 42;}int main(){sem_init(&s,0,0);for(int i=0;i<20;i++){pthread_t t;pthread_attr_t a;pthread_attr_init(&a);pthread_attr_setdetachstate(&a,PTHREAD_CREATE_DETACHED);if(pthread_create(&t,&a,f,0))return 1;}for(int i=0;i<20;i++)sem_wait(&s);thrd_t t;int r;thrd_create(&t,g,0);thrd_join(t,&r);printf("%d %d\\n",r,sysconf(_SC_NPROCESSORS_ONLN)==F_Cores()&&F_Cores()>0);}`,'42 1');
// C++
await C('cx','#include <thread>\n#include <mutex>\n#include <future>\n#include <vector>\n#include <atomic>\n#include <iostream>\n#include <shared_mutex>\n#include <chrono>\n'+`struct D{std::atomic<int>&n;~D(){n++;}};std::atomic<int> gone{0};int main(){std::vector<std::thread> v;std::mutex m;long s=0;std::atomic<long> a{0};for(int i=0;i<6;i++)v.emplace_back([&,i]{thread_local D d{gone};(void)&d;for(int k=0;k<1000;k++){std::lock_guard<std::mutex> l(m);s+=i;}a+=i;std::this_thread::sleep_for(std::chrono::milliseconds(5));});for(auto&t:v)t.join();auto f=std::async(std::launch::async,[]{return std::string("async");});std::cout<<s<<' '<<a<<' '<<f.get()<<' '<<gone<<std::endl;}`,'15000 15 async 6',{x:'cc'});
// スレッドを使わないプログラムは、これまでどおり
await C('n1',H+'int main(){pthread_t t;printf("plain\\n");return 0;}','plain',{f:''});
// 速さ: 計算が本当に並ぶか
await C('sp',H+`static double part(int k,int n){double s=0,h=1e-9;for(int i=k;i<1000000000;i+=n){double x=h*(i+.5);s+=4/(1+x*x);}return s*h;}static int N;static double r[8];static void*f(void*a){r[(int)a]=part((int)a,N);return 0;}static double run(int n){N=n;pthread_t t[8];double z=F_Tick();for(int i=0;i<n;i++)pthread_create(t+i,0,f,(void*)i);double s=0;for(int i=0;i<n;i++){pthread_join(t[i],0);s+=r[i];}if(fabs(s-3.14159265)>1e-6)puts("NG");return F_Tick()-z;}int main(){run(4);double a=run(1),b=run(4),c=run(4),d=run(4);fprintf(stderr,"%.0f %.0f %.0f\\n",b,c,d);if(c<b)b=c;if(d<b)b=d;printf("1: %.0f ms  4: %.0f ms  x%.1f\\n",a,b,a/b);}`);
{const r=await cmd(m,'sp',60000);A('4 本で 2 倍より速い',+/x([\d.]+)/.exec(r)?.[1]>2,r);console.log(r);}
// 別のスレッドが malloc したばかりの所を、すぐにまとめて写す (ブラウザーのエンジンが、伸びる前の大きさで検査して止めることがある。lib/mt.c)
m.put('/h0/USER/fresh.c',Buffer.from(`#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdatomic.h>
#define N 2000
static _Atomic(char*) box;static atomic_int turn;static char out[70000];
void*f(void*x){for(int i=0;i<N;i++){while(turn!=i*2);char*p=malloc(100000);p[65000]=1;box=p;turn=i*2+1;}return 0;}
int main(){pthread_t h;pthread_create(&h,0,f,0);int s=0;for(int i=0;i<N;i++){while(turn!=i*2+1);__builtin_memcpy(out,box,65536);s+=out[65000];turn=i*2+2;}pthread_join(h,0);printf("fresh %d\\n",s);return 0;}
`));{await cmd(m,'chd /h0/USER');await cmd(m,'cc fresh.c -pthread',30000);let n=0,r='';for(let i=0;i<10;i++){const q=await cmd(m,'fresh',15000);if(/fresh 2000/.test(q))n++;else r=q;}A('伸びたばかりのメモリーを写す',n===10,n+' '+r);}
A('最後に残らない',live()==='1:shell',live());
console.log(ok,'成功,',ng,'失敗');m.stop();process.exit(ng?1:0);
