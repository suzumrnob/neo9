// ディスクの試験 (大きくする、迷子の領域、保存係): node test/disk.test.mjs
import {boot,cmd,ready,sleep} from './h.mjs';import fs from 'node:fs';import vm from 'node:vm';
let ok=0,ng=0;const A=(n,v,x='')=>{if(v)ok++;else{ng++;console.log('NG:',n,x);}};const enc=new TextEncoder();
const id=m=>{m.view();const D=m.disk0>>2;return{blocks:m.i32[D+2],root:m.i32[D+4],map:m.i32[D+5],mapn:m.i32[D+6],free:m.i32[D+7]};};
const image=m=>{m.view();const b=m.disk0+id(m).map*4096,N=id(m).blocks;let e=0;for(let i=0;i<N;i++)if(m.u8[b+(i>>3)]>>(i&7)&1)e=i+1;return m.u8.slice(m.disk0,m.disk0+e*4096);};
const all=m=>{const o={};const w=p=>{for(const f of m.list(p))if(f.dir)w(p+'/'+f.name);else o[p+'/'+f.name]=m.get(f.fd);};w('/h0');return o;};
const same=(a,b)=>{const k=Object.keys(a);return k.length===Object.keys(b).length&&k.every(n=>b[n]&&Buffer.compare(a[n],b[n])===0);};
const still=async o=>{const m=boot(o);await ready(m);m.stop();clearInterval(m.iv);return m;};
// 古い大きさのディスク。どのファイルのものでもない領域と、途中で止まった cc の残りを入れておく
const a=boot({diskMB:256});await ready(a);const big=new Uint8Array(9e6).map((_,i)=>i*7>>3);a.put('/h0/USER/big',big);a.put('/h0/USER/日本.txt',enc.encode('こんにちは\n'));a.mkdir('/h0/TMP');a.put('/h0/TMP/keep.o',enc.encode('x'));a.stop();clearInterval(a.iv);
const before=all(a);a.put('/h0/TMP/cc3-0-d70800bd.o.tmp',new Uint8Array(3e6));a.put('/h0/TMP/cc12.wasm',new Uint8Array(1e5));const I0=id(a),img=image(a),bm=I0.map*4096;let lost=0;
for(let b=Math.ceil(img.length/4096)-1,n=0;n<1;n++)for(let k=b+1;k<b+3001;k++){img[bm+(k>>3)]|=1<<(k&7);lost++;}
const b=await still({diskMB:1024});A('入る',b.restore(img));const t=b.tidy();A('片付け',t.lost===lost&&t.tmp===2&&t.grown===1,JSON.stringify(t));{const i=id(b);A('1 GB',i.blocks===262144&&i.mapn===8&&i.map===I0.blocks,JSON.stringify(i));A('空き',i.free/256>980,i.free/256);}
b.mount();A('中身が同じ',same(before,all(b)));A('もう直す所はない',b.K.m_check()===0);A('2 度目は何もしない',b.K.m_grow(262144)===0);
// 広げた所にも書ける。いっぱいまで使って消すと元に戻る
{const f0=id(b).free;let n=0;for(;n<20&&b.put('/h0/USER/f'+n,new Uint8Array(9e7).fill(n+1))===0;n++);b.del('/h0/USER/f'+n);A('900 MB 書ける',n===10||n===11,n);A('読み返し',b.get('/h0/USER/f'+(n-1)).every(x=>x===n));for(let i=0;i<n;i++)b.del('/h0/USER/f'+i);A('空きが戻る',id(b).free===f0,id(b).free+' '+f0);A('いっぱいのあとも迷子なし',b.K.m_check()===0);}
// 細かく分かれすぎて書けないとき、取った場所を返す
{const f0=id(b).free,U='/h0/USER/',z=n=>new Uint8Array(n);let k=0,s=0,q=0,w=0;while(b.put(U+'z'+k,z(1<<26))===0)k++;b.del(U+'z'+k);while(b.put(U+'s'+s,z(4096))===0&&s<20000)s++;b.del(U+'s'+s);
// 残りを全部うめてから、1 つおきに空ける
b.del(U+'z0');for(;q<1400;q++)if(b.put(U+'q'+q,z(4096)))break;let y=0;while(b.put(U+'y'+y,z(1<<22))===0)y++;b.del(U+'y'+y);let x=0;while(b.put(U+'x'+x,z(4096))===0&&x<3000)x++;b.del(U+'x'+x);
for(let i=0;i<q;i+=2)b.del(U+'q'+i);b.K.m_check();const f1=id(b).free,r=b.put(U+'w',z(4096*1100));b.del(U+'w');A('分かれすぎると断る',f1>=1100&&r===-248,f1+' '+r);A('取った場所を返す',id(b).free===f1,id(b).free+' '+f1);A('漏れない',b.K.m_check()===0);
for(const f of b.list('/h0/USER'))if(/^[szqwxy]\d*$/.test(f.name))b.del(U+f.name);A('全部戻る',Math.abs(id(b).free-f0)<400,id(b).free+' '+f0);}
A('中身はそのまま',same(before,all(b)));
// 前のほうが細かく分かれていても、後ろに続いた空きがあれば大きいファイルを書ける
{const U='/h0/USER/';for(let i=0;i<1400;i++)b.put(U+'q'+i,new Uint8Array(4096));for(let i=0;i<1400;i+=2)b.del(U+'q'+i);b.K.m_check();const f1=id(b).free,d=new Uint8Array(4096*2557).map((_,i)=>i*13>>5),r=b.put(U+'w',d),n=(b.view(),b.i32[(b.K.m_fdp(b.find(U+'w'))>>>2)+2]);A('細切れの先に大きいファイル',r===0&&n<10,r+' '+n);A('その中身',Buffer.compare(b.get(U+'w'),d)===0);b.del(U+'w');A('その空きが戻る',id(b).free===f1);A('その迷子なし',b.K.m_check()===0);b.put(U+'one',new Uint8Array(9));A('小さいものは細切れへ',b.find(U+'one')<id(b).blocks/2);b.del(U+'one');for(const f of b.list('/h0/USER'))if(/^q\d+$/.test(f.name))b.del(U+f.name);}
// こわれた空き表は、作り直す。つじつまの合わないディスクには触らない
{const x=image(b),i=id(b);x.fill(0,i.map*4096,(i.map+8)*4096);const c=await still({diskMB:1024});c.restore(x);A('空き表を作り直す',c.K.m_check()>=0&&id(c).free===i.free&&same(before,all(c)));const q=c.K.m_fdp(c.find('/h0/USER/big'))>>>2;c.view();c.i32[q+16]=id(c).root;const f=id(c).free;A('おかしければ何もしない',c.K.m_check()===-1&&id(c).free===f);}
// 小さい所には入らない (消さずに断る)
{const c=await still({diskMB:32,heapMB:64});const n=(c.max()+1)*4096;A('大きすぎる',c.room(img.slice(0,4096),n)===-1);A('ディスクではない',c.room(new Uint8Array(4096),9e6)===0);}
// 保存係: 本物の saver.js を、にせのファイルで動かす。読み込み → 広げる → 保存 → もう一度読み込む
{let F=Buffer.from(img);const h={getSize:()=>F.length,read(v,{at}){const n=Math.max(0,Math.min(v.length,F.length-at));v.set(F.subarray(at,at+n));return n;},write(d,{at}){if(at+d.length>F.length)F=Buffer.concat([F,Buffer.alloc(at+d.length-F.length)]);F.set(d,at);h.log?.push([at/4096,d.length/4096]);return d.length;},truncate(n){F=F.subarray(0,n);},flush(){},close(){}};
const mk=()=>{const msgs=[],x={navigator:{storage:{getDirectory:async()=>({getFileHandle:async()=>({createSyncAccessHandle:async()=>h})})}},postMessage:d=>msgs.push(d),setTimeout:(f,n)=>{x.t=setTimeout(f,n);},WebAssembly,Int32Array,Uint8Array,Uint32Array,Math,Promise,Error,String};vm.runInNewContext(fs.readFileSync(new URL('saver.js',new URL('..',import.meta.url)),'utf8'),x);return{x,msgs,send:d=>x.onmessage({data:d})};};
const go=async()=>{const c=await still({diskMB:1024}),v=mk();await v.send({t:'open'});const o=v.msgs.pop();A('見出しだけ届く',o.t==='image'&&o.size===F.length&&o.head.byteLength===4096);A('場所',c.room(new Uint8Array(o.head),o.size)===1);c.u8.fill(0,c.disk0,c.disk0+o.size);c.i32.fill(0,c.K.k_dirty()>>2,(c.K.k_dirty()>>2)+8192);await v.send({t:'load',kmem:c.kmem,disk0:c.disk0});const l=v.msgs.pop();A('読めた',l?.t==='loaded',JSON.stringify(l));c.view();return{c,v};};
const p=await go(),r=p.c.tidy();A('保存係で片付け',r.lost===lost&&r.tmp===2,JSON.stringify(r));p.c.put('/h0/USER/new',big);h.log=[];await p.v.send({t:'run',kmem:p.c.kmem,kmod:p.c.o.kmod,disk0:p.c.disk0,fresh:false});for(let i=0;i<50&&!p.v.msgs.length;i++)await sleep(20);await sleep(300);clearTimeout(p.v.x.t);
A('空き表が先、見出しが最後',h.log[0]?.[0]===id(p.c).map&&h.log.at(-1)[0]===0,JSON.stringify(h.log.slice(0,3)));const s=await go();A('保存して読み直す',s.c.K.m_check()===0&&id(s.c).blocks===262144&&same({...before,'/h0/USER/new':big},all(s.c)));}
console.log(`${ok} 成功, ${ng} 失敗`);process.exit(ng?1:0);
