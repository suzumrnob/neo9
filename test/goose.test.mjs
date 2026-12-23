// Goose の試験: node test/goose.test.mjs   公式の見本 (GPU を使うものは test/goosegfx.test.py) を neo9 の中でコンパイルして動かし、公式の正しい出力 (test/goose/*.out) と 1 文字ずつ比べる
import {boot,ready,cmd,sleep} from './h.mjs';import fs from 'node:fs';
let ok=0,ng=0;const A=(n,v,x='')=>{if(v)ok++;else{ng++;console.log('NG:',n,String(x).slice(0,900));}},X=new URL('goose/',import.meta.url);
let win=null;const m=boot({cols:200,rows:100});await ready(m);m.ui={open(w){win=w;},end(){},paint(w){const o=new Uint8Array(w.w*w.h*4);if(w.grab(o)){w.o=o;w.n=(w.n||0)+1;}},screen:()=>1280|720<<16};
const T=async(c,re,ms=60000)=>{const r=await cmd(m,c,ms);A(c,typeof re==='string'?r===re:re.test(r),JSON.stringify(r));return r;},txt=n=>{const b=m.get(n);return b?new TextDecoder().decode(b):'';},put=(n,s)=>m.put('/h0/USER/'+n,Buffer.from(s));
await T('pkg goose',/を入れました/,60000);await T('goose version',/^goose neo9 \(/);await T('goose toolchain',/clang/);await cmd(m,'chd /h0/PKG/goose/samples/official');
for(const f of m.list('/h0/PKG/goose/samples/official').map(f=>f.name).filter(f=>/\.goose$/.test(f)&&!/^(27|28|29|30)_/.test(f))){const b=f.replace(/^\d+_|\.goose$/g,'');const r=await cmd(m,`goose ${f}${b==='call_c'?' --include call_c.h':''}${b==='calc'?' <data/calc.stdin':''} >/h0/USER/out`,90000);const o=txt('/h0/USER/out');A(f,o===fs.readFileSync(new URL(b+'.out',X),'utf8').replace(/\r/g,''),r+'\n'+o.slice(0,300));}
await cmd(m,'chd /h0/USER');await T('goose /h0/PKG/goose/samples/hello.goose',/こんにちは、neo9\nはな さんは 9 才[\s\S]*平均 9\.33/);
put('bad.goose','fn main() { let x: i32 = "a"; }\n');await T('goose bad.goose',/bad\.goose:1: error: expected a value of type i32/);await T('goose check bad.goose',/error/);await T('goose nofile.goose',/nofile/);
put('args.goose','import os;\nfn main() { for a in args() { print(a); } exit(3); }\n');await T('goose args.goose -- one "two 3"',/one\ntwo 3\nERROR #3/);
put('oob.goose','fn main() { var a: i32[>..] = []; a.push(1); var i = 5; print(a[i]); }\n');await T('goose oob.goose',/goose runtime error/);
put('over.goose','fn grow(a: u8[>..]&, n: i64) { a.resize(n, 1); }\nfn main() { var a: u8[>..] = []; var n = 1000000; loop { grow(a, n); n *= 2; } }\n');await T('goose over.goose',/goose runtime error: data stack overflow|Memory Fault/);
m.key(0,'goose /h0/PKG/goose/samples/swarm.goose\r');for(let i=0;i<1500&&!(win?.n>20);i++)await sleep(20);A('窓に絵が出る',win?.n>20&&new Set(new Uint32Array(win.o.buffer)).size>50,win?.n);A('題','Goose の粒'===win?.title,win?.title);if(win)win.push(1,27,27,0);A('ESC で終わる',await ready(m,0,8000),m.text().slice(-300));
await T('goose --help',/usage: goose/);m.stop();console.log(`${ok} 成功, ${ng} 失敗`);process.exit(ng?1:0);
