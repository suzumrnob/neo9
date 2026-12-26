// プロセスを走らせる係 (Web Worker)。空いている間はカーネルの中で眠り、fork されると起きてモジュールを実行する。
// システムコールは、この Worker の中からカーネルの関数を直接呼ぶ (ほかのスレッドへの往復はない)
const NODE=typeof process!=='undefined'&&!!process.versions?.node;
let post,K,kmem,ku8,ki32,id,rpc;
const cache=new Map(),EXIT={exit:1};
let pid=0,lead=0,P=0,XB=0,mem=null,pu8,pi32,inst=null,links=null,chain=null,first=true;
const rk=()=>{kmem.grow(0);ku8=new Uint8Array(kmem.buffer);ki32=new Int32Array(kmem.buffer);};
const rp=()=>{if(mem.buffer instanceof SharedArrayBuffer)mem.grow(0);pu8=new Uint8Array(mem.buffer);pi32=new Int32Array(mem.buffer);ki32[P+56>>2]=pu8.length>>10;};
class Fault extends Error{}
const chk=(a,n)=>{if((a>>>0)+(n>>>0)>pu8.length){rp();if((a>>>0)+(n>>>0)>pu8.length)throw new Fault('memory');}};
const str=(a,at=0)=>{a>>>=0;chk(a,1);let e=pu8.indexOf(0,a);if(e<0){rp();e=pu8.indexOf(0,a);if(e<0)throw new Fault('memory');}if(e-a>4000)e=a+4000;const n=e-a;ku8.set(pu8.subarray(a,e),XB+at);ku8[XB+at+n]=0;return at+n+1;};
const jstr=a=>{a>>>=0;let s='';for(;;a++){if(a>=pu8.length)chk(a,1);if(!pu8[a])return s;s+=String.fromCharCode(pu8[a]);}};
const now=()=>K.k_time(performance.timeOrigin+performance.now());
const text=new TextEncoder(),dec=new TextDecoder();
// 届いたシグナルの処理。受け手 (F$Icpt) がなければ終わる
const signal=()=>{const s=K.k_getsig(pid);if(!s)return;const f=ki32[P+24>>2];if(f&&s!==0x100)inst.exports.__indirect_function_table.get(f)(s);else quit((s===0x100?228:s)|0x200);};
const quit=s=>{EXIT.status=s;throw EXIT;};
const end=r=>{if(ki32[P+20>>2])signal();if(dl)dlup();return r;};
const rd=(p,a,n,line)=>{a>>>=0;n>>>=0;chk(a,n);let t=0;for(;;){const r=K.k_read(pid,p,n-t,line);if(r<0)return end(t?t:r);const xa=ki32[P+44>>2]>>>0,xl=ki32[P+48>>2]>>>0;if(xa+xl>ku8.length)rk();pu8.set(ku8.subarray(xa,xa+xl),a+t);if(r===1)K.k_iodone(pid,p,0);t+=xl;if(r!==1||t>=n||line&&pu8[a+t-1]===10||!xl)return end(t);}};
const wr=(p,a,n)=>{a>>>=0;n>>>=0;chk(a,n);let t=0;while(t<n){const file=K.k_ptype(pid,p)===1,m=file?n-t:Math.min(n-t,65536);if(!file){if(m<48)for(let i=0;i<m;i++)ku8[XB+i]=pu8[a+t+i];else ku8.set(pu8.subarray(a+t,a+t+m),XB);}const r=K.k_write(pid,p,m);if(r<0)return end(t?t:r);const xl=ki32[P+48>>2]>>>0;if(r===1){const xa=ki32[P+44>>2]>>>0;if(xa+xl>ku8.length)rk();ku8.set(pu8.subarray(a+t,a+t+xl),xa);K.k_iodone(pid,p,1);}t+=xl;if(!xl)break;}return end(t);};
const out=(a,n)=>{chk(a,n);pu8.set(ku8.subarray(XB,XB+n),a>>>0);};
const module_=k=>{const m=K.k_modinfo(k),crc=ki32[m+28>>2];let c=cache.get(crc);if(!c){const p=ki32[m+4>>2]>>>0,n=ki32[m+8>>2];const b=ku8.slice(p,p+n);const mod=new WebAssembly.Module(b);cache.set(crc,c={mod,mem:ki32[m+32>>2],dl:dylink(mod),js:WebAssembly.Module.customSections(mod,'js').length?dec.decode(WebAssembly.Module.customSections(mod,'js')[0]):'',im:WebAssembly.Module.imports(mod).some(i=>i.kind==='memory'),wasi:WebAssembly.Module.imports(mod).some(i=>i.module.startsWith('wasi_')),mt:WebAssembly.Module.exports(mod).some(e=>e.name==='wasi_thread_start'),ext:WebAssembly.Module.customSections(mod,'ext').length?dec.decode(WebAssembly.Module.customSections(mod,'ext')[0]):''});if(cache.size>200)cache.delete(cache.keys().next().value);}return c;};
// 位置独立モジュールの必要な大きさ (dylink.0)
const dylink=mod=>{const s=WebAssembly.Module.customSections(mod,'dylink.0');if(!s.length)return null;const u=new Uint8Array(s[0]);let i=0;const v=()=>{let r=0,h=0,b;do{b=u[i++];r|=(b&127)<<h;h+=7;}while(b&128);return r;};const o={mem:0,tab:0};while(i<u.length){const t=u[i++],n=v(),e=i+n;if(t===1){o.mem=v();v();o.tab=v();}i=e;}return o;};
// スレッドを使うプログラムでは、関数の表が Worker ごとに別なので、どのモジュールを、どこに、どの順でつないだかを
// プロセスのメモリーの中の帳面 (dl) に書いておく。ほかのスレッドは、それを見て自分の表を同じ形にする。中のデータは 1 つを分け合う
// 帳面: [鍵, 数, (種類<<16|モジュール, データの場所か関数の番号)...]  種類 1: つないだ 2: F$Entry で関数を表に入れた
let dl=0,dln=0,dlh=false;const DLMAX=8190;
const dlock=()=>{while(Atomics.compareExchange(pi32,dl>>2,0,1)!==0)Atomics.wait(pi32,dl>>2,1,20);dlh=true;},dunlock=()=>{dlh=false;Atomics.store(pi32,dl>>2,0);Atomics.notify(pi32,dl>>2,1);};
const dadd=(a,b)=>{const at=(dl>>2)+2+dln*2;pi32[at]=a;pi32[at+1]=b;Atomics.store(pi32,(dl>>2)+1,++dln);};
const dsync=()=>{const n=Atomics.load(pi32,(dl>>2)+1);while(dln<n){const at=(dl>>2)+2+dln*2,k=pi32[at]&65535,v=pi32[at+1];if(pi32[at]>>16===1)attach(k,module_(k),v>>>0,true);else setent(k,exlist(module_(k))[v]);dln++;}};
const dlup=()=>{if(dl&&!dlh&&Atomics.load(pi32,(dl>>2)+1)!==dln){dlock();try{dsync();}finally{dunlock();}}};
const exlist=c=>c.ex??=WebAssembly.Module.exports(c.mod).map(e=>e.name);
const setent=(k,s)=>{const l=links.get(k),T=inst.exports.__indirect_function_table,e=T.grow(1);T.set(e,l.I.exports[s]);l.ent.set(s,e);return e;};
const link=k=>{let l=links.get(k);if(l){if(dl)K.k_unlink(pid,k);else l.n++;return k;}const c=module_(k);if(!c.dl){K.k_unlink(pid,k);return-249;}if(!dl)return attach(k,c,-1);
dlock();try{dsync();if(links.has(k)){K.k_unlink(pid,k);return k;}if(dln>=DLMAX){K.k_unlink(pid,k);return-207;}attach(k,c,-1);dadd(1<<16|k,links.get(k).mb);return k;}finally{dunlock();}};
// again: ほかのスレッドがもうつないだ物を、同じ場所にもう 1 度。データの用意はしない
const attach=(k,c,mb,again)=>{const X=inst.exports,tab=X.__indirect_function_table;if(!again)mb=c.dl.mem?mem.grow(c.dl.mem+65535>>16)*65536:0;const tb=tab.grow(c.dl.tab||0);rp();
const env={memory:mem,__indirect_function_table:tab,__stack_pointer:X.__stack_pointer,__memory_base:new WebAssembly.Global({value:'i32'},mb),__table_base:new WebAssembly.Global({value:'i32'},tb)};for(const i of WebAssembly.Module.imports(c.mod))if(i.module==='env'&&i.kind==='function')env[i.name]=X[i.name]||(typeof Math[i.name]==='function'?Math[i.name]:()=>{throw new Fault('unresolved '+i.name);});
const gm={},gf={};for(const i of WebAssembly.Module.imports(c.mod)){const o=i.module==='GOT.mem'?gm:i.module==='GOT.func'?gf:null;if(!o)continue;let v=0;if(o===gm){const g=X[i.name];if(g instanceof WebAssembly.Global)v=g.value;}else if(typeof X[i.name]==='function'){v=tab.grow(1);tab.set(v,X[i.name]);}o[i.name]=new WebAssembly.Global({value:'i32',mutable:true},v);}
const I=new WebAssembly.Instance(c.mod,{env,os9:sys,math:Math,wasi_snapshot_preview1:wasi,'GOT.mem':gm,'GOT.func':gf});for(const n in gm)if(!gm[n].value&&I.exports[n] instanceof WebAssembly.Global)gm[n].value=mb+I.exports[n].value;for(const n in gf)if(!gf[n].value&&typeof I.exports[n]==='function'){const e=tab.grow(1);tab.set(e,I.exports[n]);gf[n].value=e;}
if(!again){I.exports.__wasm_apply_data_relocs?.();I.exports.__wasm_call_ctors?.();}links.set(k,{n:1,I,mb,ent:new Map()});return k;};
// 画面のスレッドに頼んで待つ
const rpcall=m=>{Atomics.store(rpc,id,-1);post({...m,w:id,pid,lead});Atomics.wait(rpc,id,-1);return Atomics.load(rpc,id);};
const tty=()=>K.k_getstt(pid,2,0)>=0&&ki32[XB>>2]===3?ki32[(XB>>2)+1]:-1;
let extw=null,thrw=null;const ext=n=>new Promise(r=>{extw=r;post({t:'ext',name:n,w:id,pid,term:tty()});});
const forkargs=(m,q,n)=>{const o=str(m);n=Math.min(n>>>0,65000-o);chk(q,n);ku8.set(pu8.subarray(q>>>0,(q>>>0)+n),XB+o);return n;};
const sys={
'I$Open':(n,m)=>{str(n);return end(K.k_open(pid,m));},'I$Create':(n,m,a)=>{str(n);return end(K.k_create(pid,m,a));},'I$Close':p=>end(K.k_close(pid,p)),'I$Dup':p=>K.k_dup(pid,p),
'I$Read':(p,a,n)=>rd(p,a,n,0),'I$ReadLn':(p,a,n)=>rd(p,a,n,1),'I$Write':wr,
'I$WritLn':(p,a,n)=>{chk(a,n);a>>>=0;const e=pu8.indexOf(10,a);return wr(p,a,e>=0&&e<a+n?e-a+1:n);},
'I$Seek':(p,o,w)=>K.k_seek(pid,p,o,w),'I$Delete':(n,m)=>{str(n);return end(K.k_delete(pid,m&4));},'I$MakDir':n=>{str(n);return end(K.k_makdir(pid));},'I$ChgDir':(n,m)=>{str(n);return end(K.k_chgdir(pid,m&4));},
'I$GetStt':(p,c,b)=>{const r=K.k_getstt(pid,p,c);if(r>=0&&b)out(b,c===15?40:c===0?20:0);return end(r);},'I$SetStt':(p,c,v)=>{if(c===65)str(v);return end(K.k_setstt(pid,p,c,v));},
'I$Stat':(n,m,b)=>{str(n);const r=K.k_stat(pid,m&4);if(r>=0)out(b,40);return end(r);},'I$Attr':(n,a)=>{str(n);return K.k_setattr(pid,a);},'I$Rename':(a,b)=>{str(b,str(a));return end(K.k_rename(pid));},
'I$Pipe':a=>{chk(a,8);const r=K.k_pipe(pid);if(r<0)return r;pi32[a>>2]=r&255;pi32[(a>>2)+1]=r>>8;return 0;},
'F$Fork':(m,q,n,k)=>{n=forkargs(m,q,n);now();const r=K.k_fork(pid,n,k);if(Atomics.load(ki32,K.k_want()>>2)>0)post({t:'want'});return end(r);},
'F$Chain':(m,q,n,k)=>{if(lead)return-208;n=forkargs(m,q,n);const r=K.k_chain(pid,n,k);if(r<0)return r;chain=1;throw EXIT;},
'F$Wait':a=>{const r=K.k_wait(pid);if(r<0)return end(r);if(a){chk(a,4);pi32[a>>2]=r>>8;}return end(r&255);},'F$Exit':s=>quit(s),
'F$Send':(p,s)=>{const r=K.k_send(pid,p,s);if(r>=0&&s!==1)post({t:'sig'});return end(r);},'F$Icpt':f=>{K.k_icpt(pid,f);return 0;},'F$Sleep':ms=>end(K.k_sleep(pid,ms)),'F$Cores':()=>end(globalThis.navigator?.hardwareConcurrency||4),'F$Tid':()=>pid,'F$ID':()=>end(lead||pid),'F$SPrior':(p,v)=>K.k_setprio(pid,p,v),
'F$Time':()=>Date.now(),'F$Tick':()=>performance.now(),'F$TZ':()=>-new Date().getTimezoneOffset(),'F$Parm':(a,n)=>{const l=ki32[P+52>>2];if(a){n=Math.min(n,l);chk(a,n);pu8.set(parm.subarray(0,n),a>>>0);}return l;},
'F$GPrDsc':(p,b)=>{if(p>>>0>=64||!ki32[PR+p*PS>>2])return-224;chk(b,PS);pu8.set(ku8.subarray(PR+p*PS,PR+p*PS+PS),b>>>0);return 0;},'F$GModDr':(b,n)=>{const c=K.k_mods(pid),m=Math.min(c*68,n);out(b,m);return c;},'F$GInfo':b=>{K.k_diskinfo(pid);out(b,64);return 0;},
'F$Link':n=>{str(n);const k=K.k_link(pid,1);return end(k<0?k:link(k));},'F$Load':n=>{str(n);return end(K.k_load(pid));},'F$UnLink':k=>{const l=links.get(k);if(dl)return l?0:-221;if(l&&!--l.n){links.delete(k);K.k_unlink(pid,k);return 0;}return l?0:-221;},'F$UnLoad':n=>{str(n);return end(K.k_unlink(pid,-1));},
'F$Entry':(k,n)=>{const l=links.get(k);if(!l)return-221;const s=jstr(n);let e=l.ent.get(s);if(!e){if(typeof l.I.exports[s]!=='function')return-221;if(!dl)return setent(k,s);dlock();try{dsync();e=l.ent.get(s);if(!e){if(dln>=DLMAX)return-207;e=setent(k,s);dadd(2<<16|k,exlist(module_(k)).indexOf(s));}}finally{dunlock();}}return e;},
'F$Pkg':n=>{str(n);const r=rpcall({t:'pkg',name:jstr(n),term:tty()});rk();return end(r);},
'F$Win':a=>{if(a){if(!(mem.buffer instanceof SharedArrayBuffer))return-208;win=1;return rpcall({t:'win',ptr:a>>>0});}win=0;return rpcall({t:'wend',close:1});},'F$WinCtl':(p,op,a)=>rpcall({t:'wctl',ptr:p>>>0,op,a}),'F$GL':(p,h)=>{win=1;return rpcall({t:'gl',ptr:p>>>0,hdr:h>>>0});},'F$Audio':p=>{win=1;return rpcall({t:'audio',ptr:p>>>0});},
'F$Midi':p=>{win=1;return rpcall({t:'midi',ptr:p>>>0});},'F$MidiOut':(m,at)=>{post({t:'mout',pid:lead||pid,m,at});return 0;},
'F$Glyph':(c,z,st,o,max)=>{const g=glyph(c>>>0,z,st);if(max){chk(o,g.a.length);pu8.set(g.a,o>>>0);}else{chk(o,24);const D=new DataView(mem.buffer,o>>>0,24);D.setInt32(0,g.w,true);D.setInt32(4,g.h,true);D.setInt32(8,g.ox,true);D.setInt32(12,g.oy,true);D.setFloat64(16,g.adv,true);}return 0;},
'F$Decode':(a,n,wh)=>{chk(a,n);chk(wh,8);const b=pu8.slice(a>>>0,(a>>>0)+n),r=rpcall({t:'img',data:b});if(r<=0)return r||-249;pi32[wh>>2]=r&65535;pi32[(wh>>2)+1]=r>>>16;return 0;},'F$Decoded':o=>rpcall({t:'imgget',ptr:o>>>0}),
'F$Snd':(a,n)=>{if(!a)return post({t:'snd',pid,stop:1}),0;chk(a,n*40);post({t:'snd',pid,base:performance.timeOrigin,notes:new Float64Array(mem.buffer.slice(a>>>0,(a>>>0)+n*40))});return 0;},'F$Pcm':(a,n,rate,at)=>{chk(a,n*4);post({t:'snd',pid,base:performance.timeOrigin,pcm:new Float32Array(mem.buffer.slice(a>>>0,(a>>>0)+n*4)),rate,at});return 0;},
'F$PC':(op,a,p,n)=>{let d;p>>>=0;n=Math.min(n>>>0,65536);if(p)chk(p,n);if(op===1||op===3||op===6)d=pu8.slice(p,p+n);const r=rpcall({t:'pc',op,a,data:d,n,to:XB,term:tty()});if(r>0&&(op===2||op===7))out(p,r&0xfffff);return end(r);},
'F$CRC':(a,n)=>{chk(a,n);let c=~0;for(let i=0;i<n;i+=65536){const m=Math.min(65536,n-i);ku8.set(pu8.subarray((a>>>0)+i,(a>>>0)+i+m),XB);c=K.k_crcs(c,XB,m);}return~c;},
// 関数のポインターを、型を文字で渡して呼ぶ。sig の 1 文字目は答え (v はなし)、あとは引数: i 32 ビット l 64 ビット f float d double。a は 8 バイトずつの引数で、答えは a[0] に入る
'F$Call':(f,s,a)=>{if(dl)dlup();const T=inst.exports.__indirect_function_table,g=f>0&&f<T.length?T.get(f):null,t=jstr(s),n=t.length-1;if(!g)return-221;if(n<0||g.length!==n)return-56;a>>>=0;chk(a,Math.max(8,n*8));let d=new DataView(mem.buffer);const v=[];for(let i=0;i<n;i++){const p=a+i*8,c=t[i+1];v.push(c==='d'?d.getFloat64(p,true):c==='f'?d.getFloat32(p,true):c==='l'?d.getBigInt64(p,true):d.getInt32(p,true));}
const r=g(...v);rp();d=new DataView(mem.buffer);switch(t[0]){case'd':d.setFloat64(a,r,true);break;case'f':d.setFloat32(a,r,true);break;case'l':d.setBigInt64(a,r,true);break;case'i':d.setInt32(a,r,true);}return 0;},
'F$CpyMem':(p,f,n,a)=>{n=Math.min(n>>>0,65536);f>>>=0;chk(a,n);if(p===0){if(f>=ku8.length)return 0;n=Math.min(n,ku8.length-f);pu8.set(ku8.subarray(f,f+n),a>>>0);return n;}if(p<0){const m=K.k_modinfo(-1-p);if(!ki32[m>>2])return-221;const b=ki32[m+4>>2]>>>0,z=ki32[m+8>>2];if(f>=z)return 0;n=Math.min(n,z-f);pu8.set(ku8.subarray(b+f,b+f+n),a>>>0);return n;}
if(p===pid){rp();if(f>=pu8.length)return 0;n=Math.min(n,pu8.length-f);pu8.copyWithin(a>>>0,f,f+n);return n;}if(p>=64||ki32[PR+p*PS>>2]!==2)return-224;Atomics.store(rpc,id,-1);post({t:'cpy',w:id,pid:p,from:f,n,to:XB});Atomics.wait(rpc,id,-1);const r=Atomics.load(rpc,id);if(r>0)out(a,r);return end(r);},
};
// 文字の形: ブラウザーの書体を、見えないキャンバスに描いて濃さだけ取り出す (Node での試験では四角)
let win=0,gc=null,gfont='';const glyph=(c,z,st)=>{const s=String.fromCodePoint(c<0x110000&&c>=32?c:32),wide=c>=0x1100;if(typeof OffscreenCanvas==='undefined'){const w=Math.round(z*(wide?.9:.45)),h=Math.round(z*.7);const e=c<=32;return{w:e?0:w,h:e?0:h,ox:1,oy:Math.round(z*.2),adv:wide?z:z/2,a:new Uint8Array(e?0:w*h).fill(255)};}
const S=Math.ceil(z*2)+8;if(!gc||gc.canvas.width<S){gc=new OffscreenCanvas(Math.max(S,64),Math.max(S,64)).getContext('2d',{willReadFrequently:true});gfont='';}const f=`${st&2?'italic ':''}${st&1?'700 ':''}${z}px ${st&4?'ui-monospace,Menlo,Consolas,"DejaVu Sans Mono","MS Gothic",monospace':'system-ui,"Hiragino Sans","Yu Gothic UI","Noto Sans JP",sans-serif'}`;if(f!==gfont)gc.font=gfont=f;gc.textBaseline='alphabetic';
const m=gc.measureText(s),b=Math.round(z),l=Math.ceil(Math.max(0,m.actualBoundingBoxLeft))+1,w=Math.min(gc.canvas.width,l+Math.ceil(m.actualBoundingBoxRight)+2),t=Math.ceil(m.actualBoundingBoxAscent)+1,h=Math.min(gc.canvas.height,t+Math.ceil(m.actualBoundingBoxDescent)+1);if(!(w>0&&h>0)||c<=32)return{w:0,h:0,ox:0,oy:0,adv:m.width,a:new Uint8Array(0)};gc.clearRect(0,0,w,h);gc.fillText(s,l,t);const d=gc.getImageData(0,0,w,h).data,a=new Uint8Array(w*h);for(let i=0;i<a.length;i++)a[i]=d[i*4+3];return{w,h,ox:-l,oy:b-t,adv:m.width,a};};
// ===== WASI の窓口 ===== 世の中の普通の wasm プログラム (C の標準ライブラリーや clang など) を、neo9 のシステムコールで動かす。
// WASI のファイル番号は、neo9 のパス番号そのもの。3 は今いるディレクトリ、4 は一番上のディレクトリ
const WE={201:8,203:8,200:33,207:48,208:70,214:2,215:44,216:44,218:20,221:44,245:64,248:51};
let fdn,wargs;const app={has:f=>K.k_app(pid,f,2),add:f=>K.k_app(pid,f,1),delete:f=>K.k_app(pid,f,0)};const we=r=>r>=0?0:WE[-r]??29;
const DV=()=>dv.buffer===mem.buffer&&dv.byteLength?dv:(rp(),dv=new DataView(mem.buffer));let dv=new DataView(new ArrayBuffer(0));
const w32=(a,v)=>{chk(a,4);DV().setUint32(a>>>0,v,true);},w64=(a,v)=>{chk(a,8);DV().setBigUint64(a>>>0,BigInt(Math.round(v)),true);};
const wstr=(a,n)=>{chk(a,n);return dec.decode(pu8.slice(a>>>0,(a>>>0)+n));};
// fd の下の名前 → neo9 の名前
const wpath=(fd,a,n)=>{const s=wstr(a,n),d=fdn.get(fd);if(d===undefined)return null;let r=s[0]==='/'?s:fd===3?s||'.':d+(d.endsWith('/')?'':'/')+s;// 標準ライブラリーは今いる所を / と思っているので、装置の名前で始まらないものは今いる所から探す
if(/^\/*(dev\/(null|tty)$|tmp(\/|$))/.test(r))r=r.replace(/^\/*dev\/null/,'/nil').replace(/^\/*dev\/tty/,'/term').replace(/^\/*tmp/,'/h0/TMP');
if(r[0]==='/'&&!isroot(r)&&!DEVS.test(r))r=r.replace(/^\/+(\.\/+)*/,'')||'.';return r;};
const DEVS=/^\/+(h0|term|w[1-3]|nil)(\/|$)/i;
const kstr=(s,at=0)=>{const b=text.encode(s);if(b.length>4000)return 0;ku8.set(b,XB+at);ku8[XB+at+b.length]=0;return at+b.length+1;};
const isroot=s=>/^\/+\.?$/.test(s);
const wstat=(p,a,root)=>{const X=XB>>2;const attr=root?128:ki32[X],D=(chk(a,64),DV()),F=new Float64Array(kmem.buffer,XB+16,3);a>>>=0;for(let i=0;i<64;i+=8)D.setBigUint64(a+i,0n,true);D.setBigUint64(a,1n,true);D.setBigUint64(a+8,BigInt(root?1:ki32[X+3]),true);pu8[a+16]=attr&128?3:4;D.setBigUint64(a+24,1n,true);if(!root){D.setBigUint64(a+32,BigInt(F[0]),true);for(let i=40;i<64;i+=8)D.setBigUint64(a+i,BigInt(Math.round(F[1]*1e3))*1000n,true);}};
const ftype=fd=>{const r=K.k_getstt(pid,fd,0);if(r<0)return-1;return ki32[XB>>2];};
const iov=(fd,v,n,o,f)=>{let t=0;chk(v,n*8);for(let i=0;i<n;i++){const p=DV().getUint32((v>>>0)+i*8,true),l=DV().getUint32((v>>>0)+i*8+4,true);if(!l)continue;const r=f(fd,p,l);if(r<0){if(t||r===-211)break;return we(r);}t+=r;if(r<l)break;}w32(o,t);return 0;};
const wread=(fd,p,l)=>rd(fd,p,l,ftype(fd)===3?1:0),wwrite=(fd,p,l)=>{if(app.has(fd))K.k_seek(pid,fd,0,2);return wr(fd,p,l);};
const at=(fd,off,f)=>{const s=K.k_seek(pid,fd,0,1);if(s<0)return we(s);K.k_seek(pid,fd,Number(off),0);const r=f();K.k_seek(pid,fd,s,0);return r;};
const table=(l,a,b)=>{let q=b>>>0;l.forEach((s,i)=>{const u=text.encode(s);chk(q,u.length+1);w32((a>>>0)+i*4,q);pu8.set(u,q);pu8[q+u.length]=0;q+=u.length+1;});return 0;},sizes=(l,a,b)=>{w32(a,l.length);w32(b,l.reduce((n,s)=>n+text.encode(s).length+1,0));return 0;};
const LANG=(()=>{const[l,r]=(NODE?'':self.name||navigator.language||'').split('-');return l&&l!=='en'||r?`${l}_${(r||{ja:'JP',ko:'KR',zh:'CN'}[l]||l).toUpperCase()}.UTF-8`:'C.UTF-8';})();const wenv=()=>['HOME=/h0/USER','PATH=/h0/CMDS','TERM=xterm-256color','LANG='+LANG,'TMPDIR=.'];
const wasi={
args_sizes_get:(a,b)=>sizes(wargs,a,b),args_get:(a,b)=>table(wargs,a,b),environ_sizes_get:(a,b)=>sizes(wenv(),a,b),environ_get:(a,b)=>table(wenv(),a,b),
clock_res_get:(c,o)=>{w64(o,1e3);return 0;},clock_time_get:(c,p,o)=>{chk(o,8);DV().setBigUint64(o>>>0,BigInt(Math.round((c===0?performance.timeOrigin+performance.now():performance.now())*1e3))*1000n,true);return 0;},
random_get:(a,n)=>{chk(a,n);const t=new Uint8Array(Math.min(n,65536));for(let i=0;i<n;i+=65536){const u=t.subarray(0,Math.min(65536,n-i));crypto.getRandomValues(u);pu8.set(u,(a>>>0)+i);}return 0;},
proc_exit:c=>quit(c),sched_yield:()=>0,proc_raise:s=>{K.k_send(pid,pid,s);end(0);return 0;},
fd_prestat_get:(fd,o)=>{if(!fdn.has(fd)||fd>4)return 8;w32(o,0);w32(o+4,fd===3?1:1);return 0;},fd_prestat_dir_name:(fd,a,n)=>{chk(a,1);pu8[a>>>0]=fd===3?46:47;return 0;},
fd_read:(fd,v,n,o)=>iov(fd,v,n,o,wread),fd_write:(fd,v,n,o)=>iov(fd,v,n,o,wwrite),fd_pread:(fd,v,n,off,o)=>at(fd,off,()=>iov(fd,v,n,o,wread)),fd_pwrite:(fd,v,n,off,o)=>at(fd,off,()=>iov(fd,v,n,o,wr)),
fd_close:fd=>{fdn.delete(fd);app.delete(fd);return we(K.k_close(pid,fd));},fd_renumber:(f,t)=>{K.k_close(pid,t);const l=[];let r;while((r=K.k_dup(pid,f))>=0&&r!==t)l.push(r);for(const x of l)K.k_close(pid,x);K.k_close(pid,f);return r===t?0:8;},
fd_seek:(fd,off,wh,o)=>{const r=K.k_seek(pid,fd,Number(off),wh);if(r<0)return we(r);w64(o,r);return 0;},fd_tell:(fd,o)=>{const r=K.k_seek(pid,fd,0,1);if(r<0)return we(r);w64(o,r);return 0;},
fd_sync:()=>0,fd_datasync:()=>0,fd_advise:()=>0,fd_allocate:()=>52,fd_fdstat_set_flags:(fd,f)=>{f&1?app.add(fd):app.delete(fd);return 0;},fd_fdstat_set_rights:()=>0,fd_filestat_set_times:()=>0,path_filestat_set_times:()=>0,
fd_fdstat_get:(fd,o)=>{const t=ftype(fd);if(t<0)return 8;chk(o,24);const D=DV();o>>>=0;for(let i=0;i<24;i+=8)D.setBigUint64(o+i,0n,true);pu8[o]=fdn.has(fd)?3:t===1?4:t===3||t===4?2:0;pu8[o+2]=app.has(fd)?1:0;D.setBigUint64(o+8,t===1?0x1fffffffn:0x1fffffffn&~0x24n,true);D.setBigUint64(o+16,0x1fffffffn,true);return 0;},
fd_filestat_get:(fd,o)=>{const t=ftype(fd);if(t<0)return 8;if(t!==1){chk(o,64);pu8.fill(0,o>>>0,(o>>>0)+64);pu8[(o>>>0)+16]=t===3||t===4?2:0;return 0;}if(fd===4){wstat(0,o,true);return 0;}K.k_getstt(pid,fd,15);wstat(0,o);return 0;},
fd_filestat_set_size:(fd,n)=>we(K.k_setstt(pid,fd,2,Number(n))),
path_filestat_get:(fd,fl,a,n,o)=>{const s=wpath(fd,a,n);if(s===null)return 8;if(isroot(s)){wstat(0,o,true);return 0;}if(!kstr(s))return 37;const r=K.k_stat(pid,0);if(r<0)return we(r);wstat(0,o);return 0;},
path_open:(dfd,lf,a,n,of,rt,ri,ff,o)=>{const s=wpath(dfd,a,n);if(s===null)return 8;const open=m=>{kstr(isroot(s)?'/h0':s);return K.k_open(pid,m);};let r,wt=!!(rt&64n),dir=false,m=wt?(rt&2n?3:2):1;if(of&2||isroot(s)){r=open(129);dir=true;if(r===-214)return 54;}else{r=of&8&&!(of&4)?-216:open(m);if(r>=0&&of&4){K.k_close(pid,r);return 20;}if(r===-216&&of&1||of&8&&!(of&4)){if(of&8&&!(of&1)){const q=open(1);if(q<0)return we(q);K.k_close(pid,q);}kstr(s);r=K.k_create(pid,m,0x100|0x0b);}else if(r===-214&&!wt){const q=open(129);if(q>=0){r=q;dir=true;}}}if(r<0)return we(r);if(dir)fdn.set(r,isroot(s)?'':s);if(ff&1)app.add(r);w32(o,r);end(0);return 0;},
path_create_directory:(fd,a,n)=>{const s=wpath(fd,a,n);kstr(s);return we(K.k_makdir(pid));},path_unlink_file:(fd,a,n)=>{const s=wpath(fd,a,n);kstr(s);let r=K.k_stat(pid,0);if(r<0)return we(r);if(ki32[XB>>2]&128)return 31;kstr(s);return we(K.k_delete(pid,0));},path_remove_directory:(fd,a,n)=>{const s=wpath(fd,a,n);kstr(s);let r=K.k_stat(pid,0);if(r<0)return we(r);if(!(ki32[XB>>2]&128))return 54;kstr(s);r=K.k_delete(pid,0);return r===-214?55:we(r);},
path_rename:(f,a,n,g,b,k)=>{const s=wpath(f,a,n),t=wpath(g,b,k);kstr(t);let r=K.k_stat(pid,0);if(r>=0&&!(ki32[XB>>2]&128)){kstr(t);K.k_delete(pid,0);}kstr(t,kstr(s));return we(K.k_rename(pid));},path_link:()=>52,path_symlink:()=>52,path_readlink:()=>28,
fd_readdir:(fd,b,n,ck,o)=>{let off=Number(ck),u=0;b>>>=0;chk(b,n);const save=[];for(;;){K.k_seek(pid,fd,off*64,0);const r=K.k_read(pid,fd,4096,0);if(r<0)break;const xa=ki32[P+44>>2]>>>0,xl=ki32[P+48>>2]>>>0;if(xa+xl>ku8.length)rk();const c=ku8.slice(xa,xa+xl);if(r===1)K.k_iodone(pid,fd,0);const C=new DataView(c.buffer);for(let i=0;i<c.length;i+=64,off++){const f=C.getUint32(i+56,true);if(!f)continue;let e=i;while(c[e]&&e<i+56)e++;const h=new Uint8Array(24+e-i),H=new DataView(h.buffer);H.setBigUint64(0,BigInt(off+1),true);H.setBigUint64(8,BigInt(f),true);H.setUint32(16,e-i,true);h[20]=0;h.set(c.subarray(i,e),24);const l=Math.min(h.length,n-u);pu8.set(h.subarray(0,l),b+u);u+=l;if(u>=n){w32(o,u);return 0;}}if(!xl)break;}w32(o,u);return 0;},
poll_oneoff:(i,o,n,c)=>{i>>>=0;o>>>=0;let k=0,best=null;const ev=(s,t,e)=>{chk(o+k*32,32);const D=DV();for(let q=0;q<32;q+=8)D.setBigUint64(o+k*32+q,0n,true);D.setBigUint64(o+k*32,D.getBigUint64(s,true),true);D.setUint16(o+k*32+8,e||0,true);pu8[o+k*32+10]=t;if(t)D.setBigUint64(o+k*32+16,1n,true);k++;};const wt=[];for(let q=0;q<n;q++){const s=i+q*48,D=DV(),t=pu8[s+8];if(t===0){let ms=Number(D.getBigUint64(s+24,true))/1e6;if(D.getUint16(s+40,true)&1)ms-=D.getUint32(s+16,true)===0?Date.now():performance.now();if(!best||ms<best.ms)best={ms,s};}else wt.push([s,t]);}
const t0=performance.now();for(;;){for(const[s,t]of wt){const fd=DV().getUint32(s+16,true);if(t===2||K.k_getstt(pid,fd,1)!==0)ev(s,t);}if(k||!best&&!wt.length)break;const left=best?best.ms-(performance.now()-t0):1e9;if(left<=0){ev(best.s,0);break;}K.k_sleep(pid,wt.length?Math.min(left,8):left);end(0);}w32(c,k);return 0;},
sock_accept:()=>58,sock_recv:()=>58,sock_send:()=>58,sock_shutdown:()=>58,
};
// 引数を分ける ("..." はひとまとまり、番号 1 の文字は " の代わり)
const split=u=>{const s=dec.decode(u),r=[];let i=0;for(;;){while(s[i]===' ')i++;if(i>=s.length||s[i]==='\n'||s[i]==='\r')break;let o='',q=false;while(i<s.length&&(q||s[i]!==' ')&&s[i]!=='\n'){if(s[i]==='"')q=!q;else o+=s[i]==='\x01'?'"':s[i];i++;}r.push(o);}return r;};
// ===== JavaScript で書いたモジュール ===== 区画 "js" の中身を、このプロセスの中で実行する (コンパイラーなど)。使えるのは下の os だけ
const EM={102:'Memory Fault',200:'Path Table Full',207:'Memory Full',211:'End Of File',214:'No Permission',215:'Bad Path Name',216:'Path Name Not Found',218:'File Already Exists',221:'Module Not Found',248:'Media Full'};
const kw=(fd,b)=>{for(let t=0;t<b.length;){const file=K.k_ptype(pid,fd)===1,m=file?b.length-t:Math.min(b.length-t,65536);if(!file)ku8.set(b.subarray(t,t+m),XB);const r=K.k_write(pid,fd,m);if(r<0)return end(r);const xl=ki32[P+48>>2]>>>0;if(r===1){const xa=ki32[P+44>>2]>>>0;if(xa+xl>ku8.length)rk();ku8.set(b.subarray(t,t+xl),xa);K.k_iodone(pid,fd,1);}t+=xl;if(!xl)break;}return end(b.length);};
const kr=(fd,max,line)=>{const r=K.k_read(pid,fd,max,line);if(r<0)return r;const xa=ki32[P+44>>2]>>>0,xl=ki32[P+48>>2]>>>0;if(xa+xl>ku8.length)rk();const b=ku8.slice(xa,xa+xl);if(r===1)K.k_iodone(pid,fd,0);return b;};
const bytes=x=>typeof x==='string'?text.encode(x):x,q1=s=>/[ "]/.test(s)||!s?'"'+s.replace(/"/g,'\x01')+'"':s;
const jsos=name=>({name,args:split(parm),id:pid,errmsg:e=>EM[e]||'Error',err(e){const m=new RegExp(`(?:^|\\n)${e} (.*)((?:\\n  .*)*)`).exec(this.text('/h0/SYS/errmsg')||'');return`ERROR #${e} - ${m?m[1]:this.errmsg(e)}\n`+(m&&m[2]?m[2].slice(1)+'\n':'');},exit:s=>quit(s),print:s=>kw(1,bytes(s)),eprint:s=>kw(2,bytes(s)),tick:()=>performance.now(),
line(){const r=kr(0,4096,1);if(typeof r==='number'){if(r===-255){K.k_getsig(pid);return-1;}return null;}return dec.decode(r).replace(/\n$/,'');},
read(n){kstr(n);const f=K.k_open(pid,1);if(f<0)return null;const l=[];let t=0,r;while(typeof(r=kr(f,1<<30,0))!=='number'&&r.length){l.push(r);t+=r.length;}K.k_close(pid,f);const o=new Uint8Array(t);t=0;for(const x of l){o.set(x,t);t+=x.length;}end(0);return o;},text(n){const b=this.read(n);return b&&dec.decode(b);},
write(n,d,a){kstr(n);const f=K.k_create(pid,2,0x100|(a??0x0b));if(f<0)return f;const r=kw(f,bytes(d));K.k_close(pid,f);return r;},del(n){kstr(n);return K.k_delete(pid,0);},mkdir(n){kstr(n);return K.k_makdir(pid);},chdir(n,x){kstr(n);return K.k_chgdir(pid,x?4:0);},
cwd(){let s=P+188,e=s;while(ku8[e])e++;return dec.decode(ku8.slice(s,e));},list(n){kstr(n);const f=K.k_open(pid,129);if(f<0)return null;const l=[];let r;while(typeof(r=kr(f,4096,0))!=='number'&&r.length)for(let i=0;i+64<=r.length;i+=64){const v=new DataView(r.buffer,r.byteOffset+i,64);if(!v.getUint32(56,true))continue;let e=i;while(r[e]&&e<i+56)e++;l.push(dec.decode(r.subarray(i,e)));}K.k_close(pid,f);end(0);return l.filter(x=>x!=='.'&&x!=='..').map(name=>{kstr(n+'/'+name);const g=K.k_open(pid,129);if(g>=0)K.k_close(pid,g);return{name,dir:g>=0};});},
// ネットワークから取り寄せる力は、ここ (最初から入っている JavaScript のモジュール) にだけある。普通のプログラムからは使えない
net(o){const r=rpcall({t:'net',term:tty(),...o});rk();return r;},core(n){const r=rpcall({t:'pkg',name:n,term:tty()});rk();return r;},
exists(n){kstr(n);return K.k_stat(pid,0)>=0;},
fork(n,a=[],to){const sv=[];if(to)for(const i of[1,2])if(to[i]){sv.push([i,K.k_dup(pid,i)]);K.k_close(pid,i);kstr(to[i]);K.k_create(pid,2,0x10b);}const b=text.encode(a.map(q1).join(' ')),o=kstr(n);ku8.set(b,XB+o);now();const c=K.k_fork(pid,b.length,0);for(const[i,s]of sv){K.k_close(pid,i);K.k_dup(pid,s);K.k_close(pid,s);}if(Atomics.load(ki32,K.k_want()>>2)>0)post({t:'want'});if(c<0)return-c;K.k_setstt(pid,2,64,c);for(;;){const r=K.k_wait(pid);if(r===-255){K.k_getsig(pid);continue;}if(r<0)return 0;if((r&255)===c)return r>>8;}}});
const JSF=new Map(),JSH=new Map();let jslist=[];const jsok=async s=>{if(!JSH.has(s)){const h=new Uint8Array(await crypto.subtle.digest('SHA-256',text.encode(s)));JSH.set(s,[...h].map(x=>x.toString(16).padStart(2,'0')).join(''));}return jslist.includes(JSH.get(s));};
// ===== スレッド ===== 親のプロセスのメモリーの上で、同じモジュールをもう 1 つ動かす (形は wasi-threads と同じ)
const spawn={'thread-spawn':a=>{now();const r=K.k_thread(pid,a);if(Atomics.load(ki32,K.k_want()>>2)>0)post({t:'want'});return r;}};
const group=st=>{rpcall({t:'gexit',lead,st});for(;;)Atomics.wait(rpc,id,Atomics.load(rpc,id));};// 画面側が、親と仲間ごと片付ける。ここからは戻らない
async function thread(p){const arg=ki32[P+44>>2];const M=await new Promise(r=>{thrw=r;post({t:'thr',w:id,pid:p,lead});});if(M){mem=M;own=false;rp();let name='';for(let i=P+92;ku8[i];i++)name+=String.fromCharCode(ku8[i]);wargs=[name];fdn=new Map([[3,'.'],[4,'']]);links=new Map();EXIT.status=0;
try{const c=module_(ki32[P+8>>2]);inst=new WebAssembly.Instance(c.mod,{os9:sys,math:Math,wasi_snapshot_preview1:wasi,wasi_unstable:wasi,wasi:spawn,env:{memory:mem}});dln=0;dl=ki32[(K.k_dlp()>>2)+lead]>>>0;dlup();inst.exports.wasi_thread_start(p,arg);}
catch(e){if(e===EXIT)group(EXIT.status);const m=String(e.message||e);err(name+': スレッド '+p+': '+m+'\n');group(trap(e,m));}}
dl=0;inst=null;links=null;mem=null;now();K.k_exit(p,0,1);return false;}
const trap=(e,m)=>e instanceof Fault||/memory|bounds/i.test(m)&&!/table/i.test(m)?102:/divi|remainder|unrepresentable|overflow/i.test(m)&&!/stack/i.test(m)?105:/stack|recursion/i.test(m)?106:/unreachable/i.test(m)?104:103;
const runjs=(c,crc,name)=>{let f=JSF.get(crc);if(!f)JSF.set(crc,f=new Function('os',c.js));f(jsos(name));};
let PR,PS,parm;
const err=s=>{const b=text.encode(s);ku8.set(b,XB);K.k_write(pid,2,b.length);};
async function run(p){pid=p;P=PR+p*PS;XB=K.k_xbuf(p)>>>0;chain=null;lead=ki32[P+60>>2];if(lead)return thread(p);let st=0,big=false,ch=0,mt=false,any=false;
do{chain=null;EXIT.status=0;links=new Map();const pl=ki32[P+52>>2];parm=ku8.slice(XB,XB+pl);let name='';for(let i=P+92;ku8[i];i++)name+=String.fromCharCode(ku8[i]);
try{let c=module_(ki32[P+8>>2]);if(c.ext){const n=c.ext;c=cache.get(n);if(!c){const mod=await ext(n);if(typeof mod==='string')throw new WebAssembly.LinkError(mod);cache.set(n,c={mod,mem:0,im:false,wasi:true});}}
if(c.wasi){// 入れ替わる前のプログラムが開いたままのパスを閉じる (3 と 4 は下で開き直す)
if(ch)for(let i=3;i<32;i++)K.k_close(pid,i);wargs=[name,...split(parm)];fdn=new Map();K.k_app(pid,-1,0);kstr('.');fdn.set(K.k_open(pid,129),'.');kstr('/h0');fdn.set(K.k_open(pid,129),'');}
if(c.js){if(!await jsok(c.js))throw new WebAssembly.LinkError('this JavaScript module is not a part of neo9');own=true;mem=null;runjs(c,ki32[K.k_modinfo(ki32[P+8>>2])+28>>2],name);}else{const imp={os9:sys,math:Math,wasi_snapshot_preview1:wasi,wasi_unstable:wasi,wasi:spawn};mt=c.mt;if(mt||any)mem=null;any||=mt;
if(!c.im){inst=new WebAssembly.Instance(c.mod,imp);mem=inst.exports.memory;own=true;rp();inst.exports._start();}else{const need=c.mem+(ki32[P+56>>2]+63>>6);if(own){mem=null;own=false;}if(mem&&pu8.length<=2<<20){rp();pu8.fill(0);if(pu8.length<need*65536)mem.grow(need-pu8.length/65536);}else{mem=new WebAssembly.Memory({initial:need,maximum:NODE?16384:maxp,shared:true});post({t:'mem',w:id,mem,pid});}rp();
if(mt){dl=mem.grow(1)*65536;dln=0;rp();ki32[(K.k_dlp()>>2)+pid]=dl;}imp.env={memory:mem};inst=new WebAssembly.Instance(c.mod,imp);if(inst.exports.__n9warm)warm(ki32[K.k_modinfo(ki32[P+8>>2])+28>>2]);inst.exports._start();}}st=0;}
catch(e){if(e===EXIT)st=EXIT.status;else{const m=String(e.message||e);st=trap(e,m);if(globalThis.N9DEBUG||NODE&&process.env.N9)console.error(e);err(`${name}: ${e instanceof WebAssembly.CompileError||e instanceof WebAssembly.LinkError?'cannot start - ':''}${m}\n`);}}
if(mt&&K.k_threads(pid))rpcall({t:'tkill',pid});if(dl){const n=pi32[(dl>>2)+1];for(let i=0;i<n;i++){const a=pi32[(dl>>2)+2+i*2];if(a>>16===1)K.k_unlink(pid,a&65535);}ki32[(K.k_dlp()>>2)+pid]=0;dl=0;links.clear();}if(win||mt){win=0;rpcall({t:'wend',st});}if(st&0x200)post({t:'snd',pid,stop:1});mt=false;for(const k of links.keys())K.k_unlink(pid,k);inst=null;links=null;ch=1;}while(chain);
now();big=any||!own&&mem&&mem.buffer.byteLength>16<<20;if(own){mem=null;own=false;}K.k_exit(p,st,big?0:1);return big;}
// 準備運動 (lib/warm.c): 新しいプログラムの最初の 1 回だけ、ループを持つ関数の最適化を先に始めさせる。どれが済んだかは全 Worker で共有する
const warm=crc=>{crc=crc||1;let h=(crc>>>0)%512;for(let i=0;;i++,h=(h+1)%512){if(i===512)return;const s=256+h*2,o=Atomics.compareExchange(rpc,s,0,crc);if(o&&o!==crc)continue;if(!o){const t=performance.now(),b=inst.exports.__n9warm();const ms=Math.min(60,3+b/400);Atomics.wait(rpc,s+1,0,ms);Atomics.store(rpc,s+1,1);Atomics.notify(rpc,s+1);}else Atomics.wait(rpc,s+1,0,100);return;}};
let maxp=16384,own=false;
async function boot(d){id=d.id;kmem=d.kmem;rpc=new Int32Array(d.rpc);maxp=d.maxp;jslist=d.js||[];K=new WebAssembly.Instance(d.kmod,{env:{memory:kmem}}).exports;K.__stack_pointer.value=K.k_stack(id);rk();PR=K.k_procs()>>>0;PS=K.k_psize();for(const[c,m]of d.mods||[])cache.set(c,m);K.k_newworker();post({t:'up',w:id});for(;;)if(await run(K.k_getwork(id))){post({t:'done',w:id});if(!NODE)self.close();return;}}
const on=d=>{if('thr'in d){thrw?.(d.thr);thrw=null;}else if('ext'in d){extw?.(d.ext);extw=null;}else boot(d);};
if(NODE){const{parentPort}=await import('node:worker_threads');post=m=>parentPort.postMessage(m);parentPort.on('message',on);}else{post=m=>self.postMessage(m);self.onmessage=e=>on(e.data);}
