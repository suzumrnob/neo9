// neo9 の本体を動かす側 (画面のスレッド)。カーネルのメモリーを作り、Worker をそろえ、キーを渡し、止まらないプロセスを片付ける
const NODE=typeof process!=='undefined'&&!!process.versions?.node;
export const TW=256,TH=1024,NPROC=64;
const enc=new TextEncoder(),dec=new TextDecoder();
// gzip を縮める・戻す
const gz=async(b,t,max=Infinity)=>{const l=[];let n=0;const r=new Blob([b]).stream().pipeThrough(t).getReader();for(;;){const{done,value}=await r.read();if(done)break;l.push(value);n+=value.length;if(n>max)throw new Error('too big');}const o=new Uint8Array(n);n=0;for(const x of l){o.set(x,n);n+=x.length;}return o;};
export class Machine{
// o: {kmod, disk (disk.bin), spawn() → Worker, diskMB, spare}
constructor(o){this.o=o;this.w=new Map();this.starting=0;this.mods=new Map();this.dead=new Map();this.spare=o.spare??4;
let mb=o.diskMB??1024;for(;;mb>>=1){try{this.kmem=new WebAssembly.Memory({initial:320,maximum:(mb+96)*16,shared:true});break;}catch(e){if(mb<=32)throw e;}}this.diskMB=mb;this.maxp=mb>=256?16384:4096;
this.K=new WebAssembly.Instance(o.kmod,{env:{memory:this.kmem}}).exports;const K=this.K;K.__stack_pointer.value=K.k_stack(64);this.heapMB=o.heapMB??64;
const base=(K.k_xbuf(63)>>>0)+65536,heap=this.heapMB;const need=Math.ceil((base+8*1048576+heap*1048576)/65536)+80;const cur=this.kmem.buffer.byteLength/65536;if(need>cur)this.kmem.grow(need-cur);this.view();
K.k_time(Date.now());this.disk0=K.m_init(heap,0)>>>0;this.PR=K.k_procs()>>>0;this.PS=K.k_psize();this.xb=K.k_xbuf(0)>>>0;this.rpc=new SharedArrayBuffer(4*(256+1024));this.ri=new Int32Array(this.rpc);this.grave=new Set();}
view(){this.K?.memory;this.kmem.grow(0);this.u8=new Uint8Array(this.kmem.buffer);this.i32=new Int32Array(this.kmem.buffer);this.u16=new Uint16Array(this.kmem.buffer);this.f64=new Float64Array(this.kmem.buffer);}
see(a){if(a>this.u8.length)this.view();}
get blocks(){return Math.floor((this.kmem.buffer.byteLength>this.disk0?this.diskMB+96:0)*1048576-this.disk0>>>12)||0;}
// ----- ディスク -----
format(){const max=this.max();const r=this.K.m_format(max);this.view();return r;}
// 保存してあったディスクの中身を戻す
restore(buf){const u=new Uint8Array(buf);if(this.room(u.subarray(0,4096),u.length)!==1)return false;this.u8.set(u,this.disk0);return true;}
// 保存してあったディスク (先頭の 1 ブロックと、全体の大きさ) を入れる場所を用意する → 1 用意した 0 ディスクではない -1 大きすぎる
room(head,size){if(size<8192||head.length<8||dec.decode(head.slice(0,8))!=='NEO9RBF1')return 0;if(size>this.max()*4096)return-1;const need=Math.ceil((this.disk0+size)/65536)-this.kmem.buffer.byteLength/65536;if(need>0)try{this.kmem.grow(need);}catch{return-1;}this.view();return 1;}
max(){return Math.min(262144,Math.floor(((this.diskMB+96)*1048576-this.disk0)/4096));}
// 読み込んだあとの手入れ: 迷子の領域と、途中で止まった cc の残りを片付け、今の大きさの上限まで広げる
tidy(){const r=this.K.m_check();this.view();const x=(this.list('/h0/TMP')||[]).filter(f=>!f.dir&&/^cc\d+[-.]/.test(f.name));for(const f of x)this.del('/h0/TMP/'+f.name);const g=this.K.m_grow(this.max());this.view();return{lost:r,tmp:x.length,grown:g};}
xstr(s,at=0){const b=enc.encode(s);this.u8.set(b,this.xb+at);this.u8[this.xb+at+b.length]=0;return b.length+1;}
put(path,data,attr=0x0b){this.xstr(path);const f=this.K.m_put(data.length,attr);if(f<0)return f;this.view();let o=0;for(const[a,n]of this.segs(f,data.length)){this.u8.set(data.subarray(o,o+n),a);this.K.m_mark(a,n);o+=n;}return 0;}
segs(f,size){this.see(this.K.m_fdp(f)+4096);const p=this.K.m_fdp(f)>>>0,n=this.i32[p+8>>2],r=[];for(let i=0;i<n&&size>0;i++){const a=this.disk0+(this.i32[p+64+i*8>>2]>>>0)*4096,l=Math.min(size,this.i32[p+68+i*8>>2]*4096);this.see(a+l);r.push([a,l]);size-=l;}return r;}
find(path){this.xstr(path);return this.K.m_find();}
stat(f){const p=this.K.m_fdp(f)>>>0;this.see(p+4096);return{attr:this.i32[p>>2],size:this.i32[p+16>>2]>>>0,mtime:this.f64[p+24>>3],dir:!!(this.i32[p>>2]&128)};}
get(path){const f=typeof path==='number'?path:this.find(path);if(f<0)return null;const s=this.stat(f),o=new Uint8Array(s.size);let k=0;for(const[a,n]of this.segs(f,s.size)){o.set(this.u8.subarray(a,a+n),k);k+=n;}return o;}
list(path){const b=this.get(path);if(!b)return null;const r=[],dv=new DataView(b.buffer);for(let i=0;i<b.length;i+=64){const fd=dv.getUint32(i+56,true);if(!fd)continue;let e=i;while(b[e]&&e<i+56)e++;const name=dec.decode(b.subarray(i,e));if(name[0]==='.')continue;r.push({name,fd,...this.stat(fd)});}return r.sort((a,b)=>b.dir-a.dir||(a.name.toLowerCase()<b.name.toLowerCase()?-1:1));}
mkdir(path){this.xstr(path);return this.K.m_mkdir();}
del(path){this.xstr(path);return this.K.m_del();}
// disk.bin の中身を入れる。all でなければ、利用者の作るファイル (startup) には触らない
install(all){return this.unpack(this.o.disk,all,true);}
unpack(data,all,ver){const d=new Uint8Array(data),n=new DataView(d.buffer,d.byteOffset).getUint32(4,true),h=JSON.parse(dec.decode(d.subarray(8,8+n))),b=8+n;for(const f of h.files){if(f.a&128){this.mkdir('/h0/'+f.n);continue;}// startup は、利用者が書き変えていたら触らない
if(!all&&f.n==='startup'&&this.find('/h0/startup')>0&&dec.decode(this.get('/h0/startup')).trim()!=='* /h0/startup : neo9 が起動したときに実行される手続きファイル\n* 行の始めが * ならメモ。好きな命令を書き足せます')continue;const r=this.put('/h0/'+f.n,d.subarray(b+f.o,b+f.o+f.s),f.a);if(r<0&&!ver)return r;}if(ver)this.put('/h0/SYS/version',enc.encode(h.ver),0x0b);return 0;}
version(){const b=this.get('/h0/SYS/version');return b?dec.decode(b):'';}
header(){const d=new Uint8Array(this.o.disk),n=new DataView(d.buffer,d.byteOffset).getUint32(4,true);return JSON.parse(dec.decode(d.subarray(8,8+n)));}diskver(){return this.header().ver;}
mount(){return this.K.m_mount();}
// ----- Worker -----
spawn(){let id=-1;for(let i=0;i<60;i++)if(!this.w.has(i)&&!this.grave.has(i)){id=i;break;}if(id<0)return;const w=this.o.spawn();const e={w,id,up:false,mem:null};this.w.set(id,e);this.starting++;w.onmessage=m=>this.msg(e,m.data);w.postMessage({id,kmod:this.o.kmod,kmem:this.kmem,rpc:this.rpc,maxp:this.maxp,js:this.jslist??=this.header().js||[]});}
want(){return Atomics.load(this.i32,this.K.k_want()>>2);}
// 足りなければ作る: 待っている仕事のぶんと、控えのぶん
fill(){let idle=0;this.K.k_diskinfo(0);idle=this.i32[this.xb+24>>2];let n=this.want()+this.spare-idle-this.starting;while(n-->0&&this.w.size+this.grave.size<60)this.spawn();}
msg(e,m){switch(m.t){case'up':e.up=true;this.starting--;this.fill();break;case'want':this.fill();break;case'mem':e.mem=m.mem;e.mp=m.pid;break;case'thr':this.thr(e,m,0);break;case'gexit':this.kill(m.lead,m.st,true);break;case'tkill':this.kill(m.pid,0,false);Atomics.store(this.ri,e.id,0);Atomics.notify(this.ri,e.id);break;case'done':this.ri.fill(0,256);this.w.delete(e.id);e.w.terminate?.();this.fill();break;case'sig':this.checksig();break;
case'cpy':{let r=-224;const t=this.memof(m.pid);if(t){const u=new Uint8Array(t.buffer);r=m.from>=u.length?0:Math.min(m.n,u.length-m.from);this.u8.set(u.subarray(m.from,m.from+r),m.to);}Atomics.store(this.ri,e.id,r);Atomics.notify(this.ri,e.id);break;}
case'win':case'wend':case'img':case'imgget':case'wctl':case'gl':case'audio':case'midi':(m.lead?this.gfx(m.t==='img'||m.t==='imgget'?e:this.w.get(this.P(m.lead,84)),{...m,pid:m.lead,mem:this.memof(m.lead)}):this.gfx(e,m)).then(r=>{Atomics.store(this.ri,e.id,r);Atomics.notify(this.ri,e.id);});break;
case'pc':(this.o.pc?this.o.pc.call(this,e,m):Promise.resolve(-208)).catch(x=>{console.warn(x);return-246;}).then(r=>{Atomics.store(this.ri,e.id,r);Atomics.notify(this.ri,e.id);});break;
case'net':this.net(e,m).catch(x=>{this.echo(m.term,`${x.message||x}\n`);return-216;}).then(r=>{this.view();Atomics.store(this.ri,e.id,r);Atomics.notify(this.ri,e.id);});break;
case'ext':this.ext(m.name,m.term).then(x=>e.w.postMessage({ext:x}));break;case'pkg':this.pkg(m.name,m.term).then(r=>{this.view();Atomics.store(this.ri,e.id,r);Atomics.notify(this.ri,e.id);});break;case'snd':case'mout':case'exit':break;default:if(Atomics.load(this.ri,e.id)===-1){Atomics.store(this.ri,e.id,-208);Atomics.notify(this.ri,e.id);}}this.onmsg?.(m);}
// ----- 窓 ----- プロセスのメモリーの中の決まった場所 (mods/gfx.c の W) を、画面のスレッドと分け合う。wins: 動いている窓、ui: 画面側 (win.js)
wins=new Map();rings=new Set();keys=new Set();async gfx(e,m){if(m.t==='win'){if(!e.mem)return-207;e.mem.grow?.(0);this.wend(e.id,{ptr:m.ptr,close:1});const w=new Win(e.id,m.pid,e.mem,m.ptr);this.wins.set(e.id+'/'+m.ptr,w);this.ui?.open(w);return 0;}if(m.t==='wend'){this.wend(e.id,m);return 0;}
if(m.t==='img'){try{e.pic=await this.o.decode(m.data);return e.pic?e.pic.width|e.pic.height<<16:-249;}catch{return-249;}}if(m.t==='imgget'){const p=e.pic,M=m.mem||e.mem;e.pic=null;if(!p)return-249;M.grow?.(0);new Uint8Array(M.buffer,m.ptr,p.data.length).set(p.data);return 0;}
if(m.t==='wctl'){const w=this.wins.get(e.id+'/'+m.ptr);switch(m.op){case 13:e.mem.grow?.(0);e.pad=new Int32Array(e.mem.buffer,m.ptr,32);return 0;case 1:this.wend(e.id,{ptr:m.ptr,close:1});return 0;case 8:return this.ui?.screen?.()||1280|720<<16;case 19:return this.ui?.glass?.()||-208;case 18:return Math.round((this.ui?.dpr?.()||1)*1000);case 17:{const q=e.mails??=[];if(!m.ptr){if(!q.length)return 0;const n=q[0].length;if(!n)q.shift();return n;}const b=q[0];if(!b)return 0;if(m.a>=b.length){q.shift();e.mem.grow?.(0);new Uint8Array(e.mem.buffer,m.ptr,b.length).set(b);}return b.length;}case 9:case 10:{const s=dec.decode(new Uint8Array(e.mem.buffer,m.ptr,m.a).slice());return m.op===9?(this.ui?.clip?.(s),0):await(this.ui?.msg?.(s)??0);}}if(!w)return-201;if(m.op===20)return this.ui?.ground?.(w,m.a)||0;if(m.op===2)w.name();if(m.op===3)w.size();this.ui?.ctl?.(w,m.op,m.a);return 0;}
// 3D: 窓に GPU 係 (gpu.js) を付ける
// WebGPU: GPU 係 (wgpu.js) は 1 つのプロセスに 1 つ。窓 (ptr) は、あとから付ける
if(m.t==='gl'){e.mem.grow?.(0);if(m.hdr&&new Uint32Array(e.mem.buffer,m.hdr,1)[0]===0x55504757){if(!this.ui?.wgpu)return-208;if(!m.ptr){e.gpu?.terminate();e.gpu=null;const k=await this.ui.wgpu(e.mem,m.hdr);if(!k)return-208;e.gpu=k;return 0;}const w=this.wins.get(e.id+'/'+m.ptr);if(!w||!e.gpu)return-208;return this.ui.wgcanvas(w,e.gpu,e.mem,m.hdr,m.ptr);}const w=this.wins.get(e.id+'/'+m.ptr);if(!w||!this.ui?.gl)return-208;return this.ui.gl(w,e.mem,m.hdr);}
// MIDI の鍵盤: 届いた合図を、プロセスのメモリーの中の輪に入れる。並び: 大きさ 場所 読む所 書く所 様子 台数 名前 (64 バイト) 送れる台数
// 様子 0 許可を待っている 1 使える 2 許可されなかった 3 このブラウザーにはない 4 ほかのソフトが使っている。合図は、下から 8 ビットずつ、種類とチャンネル、鍵、強さ
if(m.t==='midi'){e.mem.grow?.(0);const B=e.mem.buffer,v=new Int32Array(B,m.ptr,23);for(const r of this.keys)if(r.id===e.id&&r.ptr===m.ptr){r.stop?.();this.keys.delete(r);}if(v[0]<0)return 0;const q=new Int32Array(B,v[1],v[0]);
const r={id:e.id,ptr:m.ptr,put(x){const w=v[3];if(((w-Atomics.load(v,2))|0)<q.length){q[w&q.length-1]=x;Atomics.store(v,3,w+1|0);}},say(st,n=0,name='',outs=0){const b=new Uint8Array(64);enc.encodeInto(name,b.subarray(0,63));new Uint8Array(B,m.ptr+24,64).set(b);v[5]=n;v[22]=outs;Atomics.store(v,4,st);}};this.keys.add(r);if(this.o.midi)this.o.midi(r);else r.say(3);return 0;}
if(m.t==='audio'){e.mem.grow?.(0);const v=new Int32Array(e.mem.buffer,m.ptr,6);for(const r of this.rings)if(r.id===e.id&&r.ptr===m.ptr){r.stop?.();this.rings.delete(r);}if(v[1]<0)return 0;const r={id:e.id,ptr:m.ptr,v,t:performance.now()};this.rings.add(r);if(this.o.audio)return this.o.audio(r,e.mem.buffer);r.sim=1;return 48000;}return-208;}
post(w,b){const e=this.w.get(w.id);if(e)(e.mails??=[]).push(b);}
wend(id,m={}){if(!m.ptr){const e=this.w.get(id);if(e?.gpu){const k=e.gpu;e.gpu=null;k.postMessage({end:1});setTimeout(()=>k.terminate(),3000);}}for(const[k,w]of[...this.wins])if(w.id===id&&(!m.ptr||k===id+'/'+m.ptr)){this.wins.delete(k);w.over=true;if(!m.ptr&&this.w.get(id))this.w.get(id).pad=null;if(!w.i()[3])w.i()[4]=1;this.ui?.end(w,m);w.mem=null;}if(!m.ptr&&this.w.get(id))this.w.get(id).mails=null;if(!m.ptr)for(const s of[this.rings,this.keys])for(const r of[...s])if(r.id===id){r.stop?.();s.delete(r);}}
// × が押された: まず知らせて、返事がなければ止める
wclose(w){if(w.over)return;const at=w.i()[15];w.push(8,0,0,0);Atomics.store(w.i(),11,1);w.wake();setTimeout(()=>{if(!w.over&&!w.i()[17]){this.K.k_send(0,w.pid,2);this.checksig();}},700);setTimeout(()=>{if(!w.over&&w.i()[17]&&w.i()[16]-at<=0){this.K.k_send(0,w.pid,2);this.checksig();}},3000);}
echo(t,s){if(t<0)return;const b=enc.encode(s);this.u8.set(b,this.xb);this.K.m_echo(t,b.length);}
// 大きな外部のモジュール (clang など) と、追加の道具。取り寄せるのは初めて使うときだけ
async bar(t,what,f){let last=0,shown=false;try{return await f((n,all)=>{const now=performance.now();if(now-last>80){last=now;shown=true;this.echo(t,`\r\x1b[90m${what} ${(n/1048576).toFixed(1)} / ${(all/1048576).toFixed(1)} MB\x1b[0m\x1b[K`);}});}finally{if(shown)this.echo(t,'\r\x1b[K');}}
ext(name,t){let p=this.exts?.get(name);if(!p){(this.exts??=new Map()).set(name,p=this.bar(t,name+' を読み込んでいます',f=>this.o.loadExt(name,f)).catch(e=>{this.exts.delete(name);return String(e.message||e);}));}return p;}
async pkg(name,t){try{if(this.pkgs?.has(name))return 0;const d=await this.bar(t,name+' の道具をディスクに入れています',f=>this.o.loadPkg(name,f));this.view();const r=this.unpack(d,true);if(r<0)return r;(this.pkgs??=new Set()).add(name);return 0;}catch(e){this.echo(t,String(e.message||e)+'\n');return-216;}}
// ----- パッケージ ----- pkg 命令 (lang/pkgmain.js) から頼まれた、取り寄せ・検査・書き込み・梱包。.n9p は「N9DK、見出しの長さ、見出し (JSON)、中身」を gzip したもの
async net(e,m){const safe=p=>typeof p==='string'&&p.length<240&&p.split('/').every(x=>x&&x!=='.'&&x!=='..'&&x.length<55&&!/[\x00-\x1f]/.test(x)),up=(p,k)=>{const s=p.split('/');for(let i=k;i<s.length;i++)this.mkdir(s.slice(0,i).join('/'));};
const get=async()=>{if(m.file){const b=this.get(m.file);if(!b)throw new Error(m.file+' がありません');return b;}if(!/^(https:\/\/|http:\/\/localhost|pkg\/)/.test(m.url))throw new Error('https の場所だけが使えます');return m.quiet?this.o.fetchFile(m.url,()=>{}):this.bar(m.term,(m.what||m.url.split('/').pop())+' を取り寄せています',f=>this.o.fetchFile(m.url,f));};
if(m.op==='get'){let b;try{b=await get();}catch(x){if(m.quiet)return-216;throw x;}this.view();const w=b[0]===0&&b[1]===97&&b[2]===115&&b[3]===109;const r=this.put(m.path,b,w?0x2f:0x0b);return r<0?r:b.length;}
if(m.op==='arc'){const z=await get();if(m.sha){const h=[...new Uint8Array(await crypto.subtle.digest('SHA-256',z))].map(x=>x.toString(16).padStart(2,'0')).join('');if(h!==m.sha)throw new Error('中身が壊れています (SHA-256 が一覧と違います)');}
const b=await gz(z,new DecompressionStream('gzip'),1<<30).catch(()=>{throw new Error('.n9p ではないか、壊れています');}),v=new DataView(b.buffer,b.byteOffset),n=v.getUint32(4,true);if(dec.decode(b.subarray(0,4))!=='N9DK'||n>b.length)throw new Error('.n9p ではありません');const h=JSON.parse(dec.decode(b.subarray(8,8+n))),at=8+n;for(const f of h.files)if(!safe(f.n)||!(f.o>=0&&f.s>=0&&at+f.o+f.s<=b.length))throw new Error('使えない名前か、壊れたファイルがあります: '+f.n);const j=h.files.find(f=>f.n==='neo9.json');if(!j)throw new Error('neo9.json が入っていません');
// 前のものを消してから書くので、入りきるかを先に確かめる
{let q=0;const at2=JSON.parse(dec.decode(b.subarray(at+j.o,at+j.o+j.s))),bins=Object.values(at2.bin||{});for(const f of h.files)q+=Math.ceil(f.s/4096+1)*(bins.includes(f.n)?2:1);const fr=this.info().free;if(q>fr)throw new Error(`ディスクの空きが足りません (あと ${Math.ceil((q-fr)/256)} MB)。いらないものを pkg remove か del で消してください`);}
(e.arcs??={})[m.key||0]={b,h,at};this.view();const r=this.put(m.path,b.subarray(at+j.o,at+j.o+j.s));return r<0?r:b.length;}
if(m.op==='put'){const a=e.arcs?.[m.key||0];if(!a)return-216;delete e.arcs[m.key||0];const l=[];this.view();for(const f of a.h.files){if(f.n==='neo9.json')continue;const p=m.dir+'/'+f.n;up(p,m.dir.split('/').length+1);const d=a.b.subarray(a.at+f.o,a.at+f.o+f.s),r=this.put(p,d,d[0]===0&&d[1]===97&&d[2]===115&&d[3]===109?0x2f:0x0b);if(r<0)return r;l.push(f.n);}return this.put(m.path,enc.encode(JSON.stringify(l)));}
if(m.op==='make'){const h=[],b=[];let o=0;this.view();for(const n of m.files){const d=this.get(m.dir+'/'+n);if(!d)return-216;h.push({n,s:d.length,o});b.push(d);o+=d.length;}const j=enc.encode(JSON.stringify({files:h})),u=new Uint8Array(8+j.length+o);u.set(enc.encode('N9DK'));new DataView(u.buffer).setUint32(4,j.length,true);u.set(j,8);let k=8+j.length;for(const d of b){u.set(d,k);k+=d.length;}const z=await gz(u,new CompressionStream('gzip'));this.view();const r=this.put(m.path,z);return r<0?r:z.length;}return-208;}
P(p,o){return this.i32[this.PR+p*this.PS+o>>2];}
memof(p){if(this.P(p,0)!==2)return null;return this.w.get(this.P(p,84))?.mem||null;}
// ----- 端末 -----
// startup を動かすのは、起動して初めの 1 回だけ。足した端末では動かさない
start(term=0,cmd='shell',args=this.booted?'-i':'-l'){this.booted=true;const n=this.xstr(cmd);this.xstr(args,n);const r=this.K.m_fork(args.length,term);this.fill();return r;}
resize(t,c,r){this.K.m_resize(t,c,r);}
key(t,s){for(const c of enc.encode(s)){this.K.m_key(t,c);if(c===3||c===5)this.checksig();}}
// スレッドに、親のメモリーを渡す
thr(e,m,n){const ok=this.P(m.lead,0)===2,l=ok&&this.w.get(this.P(m.lead,84));if(l?.mem&&l.mp===m.lead)e.w.postMessage({thr:l.mem});else if(ok&&n<400)setTimeout(()=>this.thr(e,m,n+1),5);else e.w.postMessage({thr:null});}
// プロセスを、スレッドごと Worker から止めて片付ける。all でなければスレッドだけ。
// 止めたつもりの Worker が少しの間動いていることがあるので、印を付けてカーネルに入れないようにし、番号もしばらく使い回さない
kill(p,st,all,only){this.K.m_lock();if(all&&(this.P(p,0)!==2||only&&!only())){this.K.m_unlock();return false;}const l=[];for(let i=1;i<NPROC;i++)if(i!==p&&this.P(i,60)===p&&(this.P(i,0)===1||this.P(i,0)===2))l.push(i);if(all)l.push(p);for(const i of l){const run=this.P(i,0)===2,id=this.P(i,84),e=run&&this.w.get(id);if(e){this.K.m_dead(id,1);e.w.terminate();if(i===p){this.wend(id,{st:st&0x200?228:st&255});this.onmsg?.({t:'snd',pid:p,stop:1});}this.w.delete(id);this.grave.add(id);setTimeout(()=>{this.grave.delete(id);this.K.m_dead(id,0);this.fill();},4000);}this.K.m_reap(i,st);}this.K.m_unlock();this.fill();return true;}
// シグナルを受け取らないまま計算し続けるプロセスは、Worker ごと止める
checksig(){clearTimeout(this.sigt);this.sigt=setTimeout(()=>{for(let p=1;p<NPROC;p++)if(this.P(p,0)===2&&this.P(p,20)&&!this.P(p,16)){const s=this.P(p,20),l=this.P(p,60)||p;this.kill(l,(s===0x100?228:s&255)|0x200,true,()=>this.P(p,20)&&!this.P(p,16));}},250);}
tick(){this.K.k_time(performance.timeOrigin+performance.now());if(this.want())this.fill();this.o.pc?.tick(this);for(const w of this.wins.values()){this.ui?.paint(w);w.frame();}if(this.wins.size&&typeof navigator!=='undefined'&&navigator.getGamepads){let G=null;for(const w of this.wins.values()){const d=this.w.get(w.id)?.pad;if(!d)continue;G??=navigator.getGamepads();for(let i=0;i<4;i++){const g=G[i],o=i*8;d[o]=g?.connected?1:0;if(!g)continue;let b=0;g.buttons.forEach((x,k)=>{if(x.pressed&&k<17)b|=1<<k;});d[o+1]=b;for(let k=0;k<4;k++)d[o+2+k]=Math.round(Math.max(-1,Math.min(1,g.axes[k]||0))*32767);for(let k=0;k<2;k++)d[o+6+k]=Math.round((g.buttons[6+k]?.value||0)*32767);}}}for(const r of this.rings)if(r.sim){const n=performance.now(),k=Math.min(((n-r.t)*48)|0,Atomics.load(r.v,5)-r.v[4]);r.t=n;if(k>0)Atomics.add(r.v,4,k);}}
term(i){const p=this.K.k_term(i)>>2,v=this.i32;return{used:v[p],cells:v[p+1]>>>0,cols:v[p+2],rows:v[p+3],x:v[p+4],y:v[p+5],base:v[p+11],lines:v[p+12],seq:v[p+13],curon:v[p+14],bell:v[p+TITLE],refs:v[p+42],keys:(v[p+39]-v[p+38]+4096)%4096};}
// 画面の 1 行を文字列に (sb: さかのぼる行数)
line(t,y,o=this.term(t)){let s='';const a=(o.cells+((o.base+y+TH)%TH)*TW*8)>>2;for(let x=0;x<o.cols;x++){const c=this.i32[a+x*2]&0x1fffff;if(c!==0xffff&&c!==0xfffe)s+=String.fromCodePoint(c||32);}return s.replace(/ +$/,'');}
text(t=0,back=0){const o=this.term(t),r=[];for(let y=-Math.min(back,o.lines);y<o.rows;y++)r.push(this.line(t,y,o));return r.join('\n').replace(/\n+$/,'');}
procs(){const r=[];for(let p=1;p<NPROC;p++){const s=this.P(p,0);if(!s)continue;const b=this.PR+p*this.PS;const str=(o,n)=>{let e=b+o;while(this.u8[e]&&e<b+o+n)e++;return dec.decode(this.u8.slice(b+o,e));};r.push({pid:p,state:s,ppid:this.P(p,4),mod:this.P(p,8),wait:this.P(p,16),prio:this.P(p,32),mem:this.P(p,56),t0:this.f64[b+64>>3],worker:this.P(p,84),calls:this.P(p,88)>>>0,name:str(92,32),cwd:str(188,256),paths:Array.from(this.u16.slice(b+124>>1,b+188>>1))});}return r;}
modules(){const r=[],m=this.K.m_mods()>>2,z=this.K.m_msize()>>2;for(let i=0;i<256;i++){const p=m+i*z;if(!this.i32[p])continue;let e=(p+9)*4,s=e;while(this.u8[e]&&e<s+32)e++;r.push({k:i,ptr:this.i32[p+1]>>>0,size:this.i32[p+2],link:this.i32[p+3],type:this.i32[p+4],attr:this.i32[p+5],ed:this.i32[p+6],crc:this.i32[p+7]>>>0,name:dec.decode(this.u8.slice(s,e))});}return r;}
// n 番より後のできごと
events(n){const e=this.K.m_evn()>>>0,b=this.K.m_evs()>>>0,r=[];if(e-n>1000)n=e-1000;for(;n<e;n++){const p=b+n%1024*56;let q=p+24;while(this.u8[q]&&q<p+56)q++;r.push({type:this.i32[p>>2],pid:this.i32[p+4>>2],ppid:this.i32[p+8>>2],st:this.i32[p+12>>2],t:this.f64[p+16>>3],name:dec.decode(this.u8.slice(p+24,q))});}return[e,r];}
info(){this.K.k_diskinfo(0);const v=this.i32,p=this.xb>>2;return{blocks:v[p],free:v[p+1],heapfree:v[p+3]>>>0,heap:v[p+4]>>>0,pages:v[p+5],idle:v[p+6],workers:this.w.size};}
stop(){for(const e of this.w.values())e.w.terminate();}
}
const TITLE=44;
// 窓 1 つ。並びは mods/gfx.c の W: ver w h mode dirty back buf[3] ready frame(10) closed(11) ...
export class Win{constructor(id,pid,mem,ptr){this.id=id;this.pid=pid;this.mem=mem;this.at=ptr>>2;this.adv=this.i()[0]>=2;this.size();this.name();}size(){const v=this.i();this.rd=2;this.w=v[1];this.h=v[2];}name(){const v=this.i();const b=new Uint8Array(this.mem.buffer);let p=v[18]>>>0,e=p;while(b[e]&&e<p+200)e++;this.title=dec.decode(b.slice(p,e));}
i(){if(this.v?.buffer!==this.mem.buffer)this.v=new Int32Array(this.mem.buffer,this.at*4,64+1024);return this.v;}
// 新しい絵があれば、その写しを返す
grab(o){const v=this.i();let p;if(v[3]){if(!(Atomics.load(v,9)&4))return false;this.rd=Atomics.exchange(v,9,this.rd)&3;p=v[6+this.rd];}else{const d=Atomics.exchange(v,4,0);if(!d&&!this.more)return false;this.more=!!d;p=v[5];}// 描いている途中を写したかもしれないので、次のコマでもう一度写す
if((p>>>0)+o.length>this.mem.buffer.byteLength)return false;o.set(new Uint8Array(this.mem.buffer,p>>>0,o.length));return true;}
frame(){const v=this.i();Atomics.add(v,10,1);Atomics.notify(v,10);}wake(){const v=this.i();Atomics.notify(v,15);Atomics.notify(v,10);}
push(t,a,b,c){const v=this.i(),h=Atomics.load(v,15);if(h-Atomics.load(v,16)>=250)return;const l=t===4&&h!==Atomics.load(v,16)&&v[40+((h-1)&255)*4]===4?h-1:h,q=40+(l&255)*4;v[q]=t;v[q+1]=a;v[q+2]=b;v[q+3]=c;if(l===h)Atomics.add(v,15,1);Atomics.notify(v,15);if(v[0]===3&&v[27]){const g=new Int32Array(this.mem.buffer,v[27]>>>0,1);Atomics.add(g,0,1);Atomics.notify(g,0);}}
mouse(x,y,b){const v=this.i();v[12]=x;v[13]=y;v[14]=b;}hold(k,on){const v=this.i(),q=32+(k>>5&7),m=1<<(k&31);if(on)Atomics.or(v,q-13,m);on?Atomics.or(v,q,m):Atomics.and(v,q,~m);}}
