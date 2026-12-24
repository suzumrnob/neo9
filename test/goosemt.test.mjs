// Goose のスレッドの試験: node test/goosemt.test.mjs   test/goose/mt は、公式の試験 (Apache License 2.0) から選んだもの。正しい出力と 1 文字ずつ比べる
import {boot,ready,cmd,sleep} from './h.mjs';import fs from 'node:fs';
let ok=0,ng=0;const A=(n,v,x='')=>{if(v)ok++;else{ng++;console.log('NG:',n,String(x).slice(0,900));}},X=new URL('goose/mt/',import.meta.url),U='/h0/USER/';
let win=null;const m=boot({cols:200,rows:100});await ready(m);m.ui={open(w){win=w;},end(){},paint(w){const o=new Uint8Array(w.w*w.h*4);if(w.grab(o)){w.o=o;w.n=(w.n||0)+1;}},screen:()=>1280|720<<16};
const put=(n,s)=>m.put(U+n,Buffer.from(s)),out=()=>{const b=m.get(U+'out');return b?Buffer.from(b).toString():'';},T=async(n,re,ms=60000)=>{const r=await cmd(m,n,ms);A(n,re.test(r),JSON.stringify(r));return r;},left=async()=>!/スレッド/.test(await cmd(m,'procs'));
A('入れる',/を入れました/.test(await cmd(m,'pkg goose',60000)));await cmd(m,'chd '+U);m.mkdir(U+'spawn');for(const f of fs.readdirSync(new URL('spawn/',X)))put('spawn/'+f,fs.readFileSync(new URL('spawn/'+f,X)));
for(const f of fs.readdirSync(X).filter(f=>/\.goose$/.test(f))){put(f,fs.readFileSync(new URL(f,X)));const r=await cmd(m,`goose ${f} >out`,60000);A(f,out()===fs.readFileSync(new URL(f.replace('.goose','.out'),X),'utf8').replace(/\r/g,''),r+'\n'+out().slice(0,300));}
A('スレッドが残らない',await left());
// 手分けすると、本当に速くなる
put('fast.goose','import std;\nimport os;\nfn work(n: i64) -> f64 { var s = 0.0; for i in 3000000 { s += 1.0 / (i + n + 1) as f64; } return s; }\nfn main() { var a: f64[>..] = []; a.resize(64, 0.0); let t0 = clock(); for i in 64 { a[i] = work(i); } let t1 = clock(); var b: f64[>..] = []; b.resize(64, 0.0); let o = b[..]; par for i in 64 { o[i] = work(i); } let t2 = clock(); print(a == b, " ", hardware_threads(), " ", ((t1 - t0) / (t2 - t1) * 10.0) as i64); }\n');
{const r=await cmd(m,'goose fast.goose',60000),q=/true (\d+) (\d+)/.exec(r);A('par for が速い',q&&(+q[1]<4||+q[2]>15),r);console.log('par for:',q?q[2]/10+' 倍 (コア '+q[1]+')':r);}
// スレッドを作っては終わらせる。場所を使い回せるので、足りなくならない
put('many.goose','thread_fn w(n: i64) { var a: u8[>..] = []; a.resize(1000000, 7); qput(n + a.len); }\nfn main() { var s = 0; for i in 400 { let id = thread_spawn(w, i); s += qget<i64>(); thread_wait(id); } print("sum ", s); }\n');await T('goose many.goose',/sum 400079800/);
// 待ち合わせたまま増やしすぎると、わけを言って止まる
put('full.goose','struct Go { x: i32 }\nthread_fn w() { let g = qget<Go>(); }\nfn main() { for i in 80 { thread_spawn(w); } qput(Go { x: 1 }); }\n');await T('goose full.goose',/cannot create thread/);A('止まったあとも残らない',await left());
// 1 つのスレッドの誤りで、全体が終わる。はみ出しも見つかる
put('oob.goose','thread_fn w(n: i64) { var a: i32[>..] = [1]; print(a[n]); }\nfn main() { thread_wait(thread_spawn(w, 5)); print("no"); }\n');A('誤りで終わる',await cmd(m,'goose oob.goose',60000).then(r=>/index 5 out of bounds/.test(r)&&!/^no$/m.test(r)));
put('over.goose','fn grow(a: u8[>..]&, n: i64) { a.resize(n, 1); }\nthread_fn w() { var a: u8[>..] = []; var n = 1000000; loop { grow(a, n); n += 1000000; } }\nfn main() { thread_wait(thread_spawn(w)); }\n');await T('goose over.goose',/data stack overflow: a value on worker 0's/);
await T('goose run --debug thread_contained_many.goose',/200 returned, 100 aborted/);
// 窓の見本
for(const f of['hello','swarm','mandel_mt','geese','fireworks','marbles','fountain','mix/mix']){const r=await cmd(m,'goose build /h0/PKG/goose/samples/'+f+'.goose',60000);A(f+' に警告がない',/built/.test(r)&&!/warning/.test(r),r);}
m.key(0,'goose /h0/PKG/goose/samples/mandel_mt.goose\r');for(let i=0;i<2000&&!(win?.n>5);i++)await sleep(20);A('窓に絵が出る',win?.n>5&&new Set(new Uint32Array(win.o.buffer)).size>50,win?.n);if(win){win.push(1,32,32,0);const n=win.n;for(let i=0;i<500&&win.n<n+3;i++)await sleep(20);A('切りかえ',win.n>=n+3,win.n);win.push(1,27,27,0);}A('ESC で終わる',await ready(m,0,8000),m.text().slice(-300));A('最後も残らない',await left());
for(const f of['geese','fireworks','marbles']){win=null;m.key(0,'goose /h0/PKG/goose/samples/'+f+'.goose\r');for(let i=0;i<2000&&!(win?.n>20);i++)await sleep(20);A(f+' の絵が動く',win?.n>20&&new Set(new Uint32Array(win.o.buffer)).size>50,win?.n);if(win){win.push(1,32,32,0);const n=win.n;for(let i=0;i<500&&win.n<n+20;i++)await sleep(20);A(f+' が続く',win.n>=n+20,win.n);win.push(1,27,27,0);}A(f+' が ESC で終わる',await ready(m,0,8000),m.text().slice(-300));A(f+' のあとに残らない',await left());}
m.stop();console.log(`${ok} 成功, ${ng} 失敗`);process.exit(ng?1:0);
