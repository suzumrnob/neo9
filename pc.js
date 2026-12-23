// パソコンのプログラムとの橋 (画面のスレッド側)。パソコンで動いている pc/windows.txt か pc/neo9-pc.py と、WebSocket で話す。
// 1 つのまとまり: 種類 1 バイト、番号 4 バイト、中身。 行き: 1 始める 6 種類を調べる 2 入力 3 入力の終わり 4 止める 5 読んだ量  帰り: 1 始まった 2 出力 3 エラー出力 4 終わった 5 読んだ量 6 断り 7 許可待ち 8 もう読まない 9 窓のアプリ
// つなぎに行くのは pc 命令が使われたときだけ (ブラウザーが利用者に許可を聞くため)。合言葉は neo9 のディスクには置かない
const enc=new TextEncoder(),dec=new TextDecoder(),WIN=1<<20;
export class PC{constructor(o={}){this.o=o;this.port=o.port||9009;this.S=new Map();this.id=0;this.t=0;}
key(){return this.o.get?.('pckey')||'';}
close(){const w=this.ws;this.ws=null;w?.close();this.lost();}
lost(){for(const s of this.S.values())if(s.exit===null){s.exit=255;s.err='パソコンの橋と切れました';this.ring(s);}}
ring(s){const w=s.w;s.w=[];for(const f of w)f();}wait(s){return new Promise(r=>s.w.push(r));}
connect(key=this.key()){if(this.ws?.readyState===1&&this.os)return Promise.resolve();if(this.going)return this.going;if(!key)return Promise.reject(new Error('まだパソコンとつないだことがありません。  pc  と打つと、はじめかたが出ます'));
return this.going=new Promise((ok,ng)=>{let w,up=false,said=false;try{w=(this.o.ws||(u=>new WebSocket(u)))(`ws://127.0.0.1:${this.port}/`);}catch(e){return ng(e);}w.binaryType='arraybuffer';this.ws=w;this.os='';
w.onopen=()=>{up=true;w.send('neo9 1 '+key);};w.onmessage=e=>{const d=e.data;if(typeof d!=='string'){this.take(new Uint8Array(d));return;}if(d.startsWith('ok 1 ')){this.os=d.slice(5);ok();}else{said=true;ng(new Error('合言葉が違います。パソコンの窓に出ている  pc -k …  を、そのまま打ってください'));w.close();}};
w.onclose=()=>{if(this.ws===w){this.ws=null;this.os='';this.lost();}if(!said)ng(new Error(up?'パソコンの橋が、つなぎを切りました':'パソコンの橋につながりません。橋の窓が開いているか、ブラウザーの「ほかのアプリへのアクセス」が許可されているかを確かめてください (pc で、はじめかた)'));};}).finally(()=>{this.going=null;});}
send(t,id,d){if(this.ws?.readyState!==1)return;const n=d?.length||0,b=new Uint8Array(5+n);b[0]=t;new DataView(b.buffer).setUint32(1,id,true);if(n)b.set(d,5);this.ws.send(b);}
take(b){const id=new DataView(b.buffer,b.byteOffset).getUint32(1,true),s=this.S.get(id),d=b.subarray(5),v=()=>new DataView(d.buffer,d.byteOffset);if(!s)return;
switch(b[0]){case 1:s.up=true;s.ask=false;break;case 2:case 3:{const k=b[0]-2,x=s.dec?enc.encode(s.dec[k].decode(d,{stream:true})):d;s.q.push({k,d:x,at:0,raw:d.length});break;}case 4:s.exit=v().getInt32(0,true);break;case 5:s.room+=v().getUint32(0,true);break;case 6:s.err=dec.decode(d);s.exit=255;break;case 7:s.ask=true;break;case 8:s.shut=true;break;case 9:s.gui=true;break;}this.ring(s);}
kill(s){if(s.exit===null)this.send(4,s.id);}
who(M,p){return M.f64[M.PR+p*M.PS+64>>3];}
// 頼んだプロセスが途中で止められたら、パソコンの側も止める
tick(M){const n=performance.now();if(!this.S.size||n-this.t<300)return;this.t=n;for(const s of[...this.S.values()])if(M.P(s.pid,0)!==2||this.who(M,s.pid)!==s.t0){this.kill(s);this.S.delete(s.id);s.shut=true;if(s.exit===null)s.exit=255;this.ring(s);for(const[p,t]of s.by)if(M.P(p,0)===2&&this.who(M,p)===t){M.K.k_send(0,p,2);M.checksig();}}}
// つなぐ。待つようなら、何を待っているかを端末に出す
async link(M,m,key){let on=0;const t=setTimeout(()=>{on=1;M.echo(m.term,'\x1b[90mつないでいます… ブラウザーが許可を聞いてきたら「許可」を押してください\x1b[0m');},700);try{await this.connect(key);}finally{clearTimeout(t);if(on)M.echo(m.term,'\r\x1b[K');}}
async call(M,e,m){const s=this.S.get(m.a),put=(b,at=0)=>{M.view();M.u8.set(b,m.to+at);return b.length;};
switch(m.op){
case 1:{try{await this.link(M,m);}catch(x){M.echo(m.term,`pc: ${x.message}\n`);return-246;}const w=dec.decode(m.data).split('\0'),f=w.shift(),j=f.includes('j'),id=++this.id,x={id,pid:m.pid,t0:this.who(M,m.pid),q:[],w:[],room:WIN,ack:0,exit:null,err:'',by:new Map(),dec:j?[new TextDecoder('shift_jis'),new TextDecoder('shift_jis')]:null};this.S.set(id,x);this.send(f.includes('t')?6:1,id,enc.encode(w.join('\0')));let told=0;const t=setTimeout(()=>{if(x.ask&&!x.up&&x.exit===null){told=1;M.echo(m.term,'\x1b[90mパソコンの窓で、許可を待っています…\x1b[0m');}},400);
while(!x.up&&x.exit===null)await this.wait(x);clearTimeout(t);if(told)M.echo(m.term,'\r\x1b[K');if(!x.up){this.S.delete(id);if(x.err)M.echo(m.term,`pc: ${x.err}\n`);return-214;}if(x.gui){this.S.delete(id);if(f.includes('p'))M.echo(m.term,'pc: 窓のアプリなので、パイプはつながりません (開くだけです)\n');return 0;}return id;}
case 2:{if(!s)return-201;while(!s.q.length&&s.exit===null)await this.wait(s);if(!s.q.length)return 0;const k=s.q[0].k;let n=0;while(s.q.length&&s.q[0].k===k&&n<m.n){const c=s.q[0],p=c.d.subarray(c.at,c.at+m.n-n);n+=put(p,n);c.at+=p.length;if(c.at>=c.d.length){s.q.shift();s.ack+=c.raw;}}
if(s.ack>=131072||!s.q.length&&s.ack){const b=new Uint8Array(4);new DataView(b.buffer).setUint32(0,s.ack,true);s.ack=0;if(s.exit===null)this.send(5,s.id,b);}return n?n|k<<20:this.call(M,e,m);}
case 3:{if(!s)return-201;s.by.set(m.pid,this.who(M,m.pid));if(!m.data.length){if(s.exit===null)this.send(3,s.id);return 0;}while(s.room<=0&&s.exit===null&&!s.shut)await this.wait(s);if(s.exit!==null||s.shut)return-245;s.room-=m.data.length;this.send(2,s.id,m.data);return m.data.length;}
case 4:if(s)this.kill(s);return 0;
case 5:{if(!s)return-201;while(s.exit===null)await this.wait(s);this.S.delete(s.id);if(s.err)M.echo(m.term,`pc: ${s.err}\n`);return s.exit&&(s.exit&255||255);}
case 6:{const k=dec.decode(m.data).toUpperCase().replace(/[^A-Z0-9]/g,'');this.close();try{await this.link(M,m,k);}catch(x){M.echo(m.term,`pc: ${x.message}\n`);return-246;}this.o.set?.('pckey',k);return 0;}
case 7:{if(this.key())await this.connect().catch(()=>{});const U=this.o.url||'https://suzumrnob.github.io/neo9/',w='  Windows: PowerShell の窓を開いて、貼り付ける\n    irm '+U+'pc/windows.txt | iex\n',x='  Mac / Linux: ターミナルに貼り付ける\n    curl -fsSo neo9-pc.py '+U+'pc/neo9-pc.py && python3 neo9-pc.py\n';return put(enc.encode(this.os?`パソコン (${this.os}) とつながっています\n`:`パソコンとは、つながっていません。\nはじめかた\n1. パソコンで、橋を動かす (そのまま開いておく)\n${/Win/.test(this.o.platform||'Win')?w+x:x+w}2. その窓に出る  pc -k …  を、ここで打つ (最初の 1 回だけ)\n`));}}return-208;}}
