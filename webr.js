// R (統計とグラフ)。ブラウザー用の R の webR を、パソコンとの橋 (pc.js) と同じ出入口につなぐ。名前が webr のときだけ受けて、ほかは元の橋へ渡す
//   pc webr            標準入力のプログラムを動かす       pc webr -e 式   標準入力は /tmp/stdin で読める
//   pc webr -p 式      グラフを PNG で標準出力へ          pc webr -s      動かしたまま、1 行ずつ。答えの終わりは \x04 の行、グラフは「\x05PNG 大きさ」の行と中身
const enc=new TextEncoder(),dec=new TextDecoder(),BASE='https://webr.r-wasm.org/v0.6.0/',FIRST=1<<20,NET='https://webr.r-wasm.org https://repo.r-wasm.org';
// 閉じた枠の中の仕事。枠からは neo9 のディスクにもページにも触れず、ネットで話せる相手は webR の配り元だけ (R の関数で、ほかへ送ることも読むこともできない)
// 枠の番地は null なので、webR が番地を組み立てる所だけ助ける
const PAGE=`<meta http-equiv="Content-Security-Policy" content="default-src 'none';script-src 'unsafe-inline' 'unsafe-eval' blob: ${NET};worker-src blob: ${NET};connect-src blob: data: ${NET};img-src blob: data:;font-src data: ${NET}"><script>const U=URL;URL=class extends U{constructor(a,b){super(a,b==='null'?undefined:b)}};</script><script type="module">
let w;const up=import('${BASE}webr.mjs').then(({WebR,ChannelType})=>{w=new WebR({baseUrl:'${BASE}',channelType:ChannelType.PostMessage});return w.init();});
onmessage=e=>{const p=e.ports[0];p.onmessage=async({data:m})=>{const h=await new w.Shelter();try{
if(m.input)await w.FS.writeFile('/tmp/stdin',m.input);
const r=await h.captureR(m.code,{withAutoprint:true,captureStreams:true,captureConditions:false,captureGraphics:{width:600,height:450}});
let png=null;if(r.images.length){const i=r.images.at(-1),c=new OffscreenCanvas(i.width,i.height);c.getContext('2d').drawImage(i,0,0);png=new Uint8Array(await(await c.convertToBlob({type:'image/png'})).arrayBuffer());}
p.postMessage({i:m.i,out:r.output.map(o=>[o.type==='stderr'?1:0,String(o.data)]),png});}catch(x){p.postMessage({i:m.i,err:String(x.message||x)});}finally{h.purge();}};
up.then(()=>p.postMessage({up:1}),()=>p.postMessage({bad:1}));};
</script>`;
const LOST='R を読みこめませんでした。R は、使うときに webr.r-wasm.org から取り寄せます。インターネットにつながっているかを確かめて、もう一度動かしてください';
// 1 つの R。止めるときは枠ごと捨てる (計算の途中でも止まる)
class One{constructor(){this.n=0;this.W=new Map();this.up=new Promise((ok,ng)=>{const f=this.f=document.createElement('iframe'),t=setTimeout(()=>ng(new Error(LOST)),60000);f.sandbox='allow-scripts';f.hidden=true;f.srcdoc=PAGE;
f.onload=()=>{const c=new MessageChannel();this.p=c.port1;this.p.onmessage=({data:m})=>{if(m.up){clearTimeout(t);ok();}else if(m.bad){clearTimeout(t);ng(new Error(LOST));}else{this.W.get(m.i)?.(m);this.W.delete(m.i);}};f.contentWindow.postMessage(0,'*',[c.port2]);};document.body.append(f);});this.up.catch(()=>{});}
run(code,input){return new Promise(r=>{const i=++this.n;this.W.set(i,r);this.p.postMessage({i,code,input});});}
end(){this.dead=true;this.f.remove();for(const f of this.W.values())f({err:'止めました'});this.W.clear();}}
export class WR{constructor(pc){this.pc=pc;this.S=new Map();this.id=FIRST;this.idle=null;}
ring(s){for(const f of s.w.splice(0))f();}wait(s){return new Promise(r=>s.w.push(r));}
put(s,k,d){s.q.push([k,typeof d==='string'?enc.encode(d):d]);}
push(s,m){if(m.err){this.put(s,1,'Error: '+m.err+'\n');s.bad=1;}else{if(!s.png)for(const[k,t]of m.out)this.put(s,k,t+'\n');if(m.png){if(s.live)this.put(s,0,`\x05PNG ${m.png.length}\n`);if(s.live||s.png)this.put(s,0,m.png);}else if(s.png){this.put(s,1,'グラフがありません。-p には plot(...) のような、絵をかく式を渡してください\n');s.bad=1;}}this.ring(s);}
// 使い終わった R は、中を空にして 1 つだけ取っておく (次の起動が速い)
async done(s,code){s.exit=code;this.ring(s);const r=s.r;if(r.dead)return;if(this.idle)return r.end();this.idle=r;r.up=r.run('rm(list=ls(all.names=TRUE));unlink("/tmp/stdin");while(dev.cur()>1)dev.off()').then(()=>{});}
kill(s){if(s.exit===null){s.exit=255;s.r.end();this.ring(s);}}
tick(M){this.pc.tick(M);const n=performance.now();if(!this.S.size||n-(this.t||0)<300)return;this.t=n;const who=p=>M.f64[M.PR+p*M.PS+64>>3];
for(const s of this.S.values())if(s.own&&s.r.W.size&&(M.P(s.own[0],0)!==2||who(s.own[0])!==s.own[1]))this.kill(s);   // 頼んだプログラムが、計算の途中で終わった
for(const[id,s]of[...this.S])if(M.P(s.pid,0)!==2||who(s.pid)!==s.t0){this.kill(s);this.S.delete(id);for(const[p,t]of s.by)if(M.P(p,0)===2&&who(p)===t){M.K.k_send(0,p,2);M.checksig();}}}
async call(M,e,m){const who=p=>M.f64[M.PR+p*M.PS+64>>3];
if(m.op===1){const w=dec.decode(m.data).split('\0');if(w[2]!=='webr')return this.pc.call(M,e,m);const a=w.slice(3),r=this.idle||new One();this.idle=null;
const s={r,q:[],w:[],in:[],exit:null,pid:m.pid,t0:who(m.pid),by:new Map(),live:a[0]==='-s',own:a[0]==='-s'&&+a[1]?[+a[1],who(+a[1])]:null,png:a[0]==='-p',code:/^-[ep]$/.test(a[0])?a.slice(1).join(' '):null},id=++this.id;this.S.set(id,s);
let on=0;const t=setTimeout(()=>{on=1;M.echo(m.term,'\x1b[90mR を読みこんでいます…\x1b[0m');},700);let bad='';try{await Promise.race([r.up,new Promise(k=>{s.w.push(k);})]);}catch(x){bad=x.message;}clearTimeout(t);if(on)M.echo(m.term,'\r\x1b[K');if(bad||s.exit!==null){r.end();this.S.delete(id);if(bad)M.echo(m.term,`webr: ${bad}\n`);return-246;}
if(!w[0].includes('p')&&!s.live&&s.code!==null)this.fire(s);return id;}
if(m.op<2||m.op>5||m.a<FIRST)return this.pc.call(M,e,m);const s=this.S.get(m.a);if(!s)return-201;
switch(m.op){
case 2:{while(!s.q.length&&s.exit===null)await this.wait(s);if(!s.q.length)return 0;const c=s.q[0],p=c[1].subarray(0,m.n);M.view();M.u8.set(p,m.to);if(p.length<c[1].length)c[1]=c[1].subarray(p.length);else s.q.shift();return p.length?p.length|c[0]<<20:this.call(M,e,m);}
case 3:{s.by.set(m.pid,who(m.pid));if(s.exit!==null)return-245;if(!m.data.length){if(s.live)(s.last||Promise.resolve()).then(()=>s.exit===null&&this.done(s,0));else this.fire(s);return 0;}
if(!s.live){s.in.push(m.data);return m.data.length;}s.dec??=new TextDecoder();const L=((s.buf||'')+s.dec.decode(m.data,{stream:true})).split('\n');s.buf=L.pop();for(const l of L)s.last=(s.last||Promise.resolve()).then(()=>s.exit===null?s.r.run(l):null).then(r=>{if(r&&s.exit===null){this.push(s,r);this.put(s,0,'\x04\n');this.ring(s);}});return m.data.length;}
case 4:this.kill(s);return 0;
case 5:while(s.exit===null)await this.wait(s);this.S.delete(m.a);return s.exit;}}
async fire(s){if(s.fired)return;s.fired=true;const d=new Uint8Array(await new Blob(s.in).arrayBuffer()),r=await s.r.run(s.code??dec.decode(d),s.code!==null?d:null);if(s.exit!==null)return;this.push(s,r);this.done(s,s.bad?1:0);}}
