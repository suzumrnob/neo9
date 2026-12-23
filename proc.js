// プロセスを走らせる係 (Web Worker)。空いている間はカーネルの中で眠り、fork されると起きてモジュールを実行する。
// システムコールは、この Worker の中からカーネルの関数を直接呼ぶ (ほかのスレッドへの往復はない)
const NODE=typeof process!=='undefined'&&!!process.versions?.node;
let post,K,kmem,ku8,ki32,id,rpc;
const cache=new Map(),EXIT={exit:1};
let pid=0,P=0,XB=0,mem=null,pu8,pi32,inst=null,links=null,chain=null,first=true;
const rk=()=>{kmem.grow(0);ku8=new Uint8Array(kmem.buffer);ki32=new Int32Array(kmem.buffer);};
const rp=()=>{pu8=new Uint8Array(mem.buffer);pi32=new Int32Array(mem.buffer);ki32[P+56>>2]=pu8.length>>10;};
class Fault extends Error{}
const chk=(a,n)=>{if((a>>>0)+(n>>>0)>pu8.length){rp();if((a>>>0)+(n>>>0)>pu8.length)throw new Fault('memory');}};
const str=(a,at=0)=>{a>>>=0;chk(a,1);let e=pu8.indexOf(0,a);if(e<0){rp();e=pu8.indexOf(0,a);if(e<0)throw new Fault('memory');}if(e-a>4000)e=a+4000;const n=e-a;ku8.set(pu8.subarray(a,e),XB+at);ku8[XB+at+n]=0;return at+n+1;};
const jstr=a=>{a>>>=0;let s='';for(;pu8[a];a++)s+=String.fromCharCode(pu8[a]);return s;};
const now=()=>K.k_time(performance.timeOrigin+performance.now());
const text=new TextEncoder();
// 届いたシグナルの処理。受け手 (F$Icpt) がなければ終わる
const signal=()=>{const s=K.k_getsig(pid);if(!s)return;const f=ki32[P+24>>2];if(f&&s!==0x100)inst.exports.__indirect_function_table.get(f)(s);else quit(s===0x100?228:s);};
const quit=s=>{EXIT.status=s;throw EXIT;};
const end=r=>{if(ki32[P+20>>2])signal();return r;};
const rd=(p,a,n,line)=>{a>>>=0;n>>>=0;chk(a,n);let t=0;for(;;){const r=K.k_read(pid,p,n-t,line);if(r<0)return end(t?t:r);const xa=ki32[P+44>>2]>>>0,xl=ki32[P+48>>2]>>>0;if(xa+xl>ku8.length)rk();pu8.set(ku8.subarray(xa,xa+xl),a+t);if(r===1)K.k_iodone(pid,p,0);t+=xl;if(r!==1||t>=n||line&&pu8[a+t-1]===10||!xl)return end(t);}};
const wr=(p,a,n)=>{a>>>=0;n>>>=0;chk(a,n);let t=0;while(t<n){const file=K.k_ptype(pid,p)===1,m=file?n-t:Math.min(n-t,65536);if(!file){if(m<48)for(let i=0;i<m;i++)ku8[XB+i]=pu8[a+t+i];else ku8.set(pu8.subarray(a+t,a+t+m),XB);}const r=K.k_write(pid,p,m);if(r<0)return end(t?t:r);const xl=ki32[P+48>>2]>>>0;if(r===1){const xa=ki32[P+44>>2]>>>0;if(xa+xl>ku8.length)rk();ku8.set(pu8.subarray(a+t,a+t+xl),xa);K.k_iodone(pid,p,1);}t+=xl;if(!xl)break;}return end(t);};
const out=(a,n)=>{chk(a,n);pu8.set(ku8.subarray(XB,XB+n),a>>>0);};
const module_=k=>{const m=K.k_modinfo(k),crc=ki32[m+28>>2];let c=cache.get(crc);if(!c){const p=ki32[m+4>>2]>>>0,n=ki32[m+8>>2];const b=ku8.slice(p,p+n);const mod=new WebAssembly.Module(b);cache.set(crc,c={mod,mem:ki32[m+32>>2],dl:dylink(mod)});if(cache.size>200)cache.delete(cache.keys().next().value);}return c;};
// 位置独立モジュールの必要な大きさ (dylink.0)
const dylink=mod=>{const s=WebAssembly.Module.customSections(mod,'dylink.0');if(!s.length)return null;const u=new Uint8Array(s[0]);let i=0;const v=()=>{let r=0,h=0,b;do{b=u[i++];r|=(b&127)<<h;h+=7;}while(b&128);return r;};const o={mem:0,tab:0};while(i<u.length){const t=u[i++],n=v(),e=i+n;if(t===1){o.mem=v();v();o.tab=v();}i=e;}return o;};
const link=k=>{let l=links.get(k);if(l){l.n++;return k;}const c=module_(k);if(!c.dl){K.k_unlink(pid,k);return-249;}const X=inst.exports,tab=X.__indirect_function_table;const mb=c.dl.mem?mem.grow(c.dl.mem+65535>>16)*65536:0,tb=tab.grow(c.dl.tab||0);rp();
const env={memory:mem,__indirect_function_table:tab,__stack_pointer:X.__stack_pointer,__memory_base:new WebAssembly.Global({value:'i32'},mb),__table_base:new WebAssembly.Global({value:'i32'},tb)};for(const i of WebAssembly.Module.imports(c.mod))if(i.module==='env'&&i.kind==='function')env[i.name]=X[i.name]||(()=>{throw new Fault('unresolved '+i.name);});
const I=new WebAssembly.Instance(c.mod,{env,os9:sys,math:Math});I.exports.__wasm_apply_data_relocs?.();I.exports.__wasm_call_ctors?.();links.set(k,{n:1,I,ent:new Map()});return k;};
const forkargs=(m,q,n)=>{const o=str(m);n=Math.min(n>>>0,65000-o);chk(q,n);ku8.set(pu8.subarray(q>>>0,(q>>>0)+n),XB+o);return n;};
const sys={
'I$Open':(n,m)=>{str(n);return end(K.k_open(pid,m));},'I$Create':(n,m,a)=>{str(n);return end(K.k_create(pid,m,a));},'I$Close':p=>end(K.k_close(pid,p)),'I$Dup':p=>K.k_dup(pid,p),
'I$Read':(p,a,n)=>rd(p,a,n,0),'I$ReadLn':(p,a,n)=>rd(p,a,n,1),'I$Write':wr,
'I$WritLn':(p,a,n)=>{chk(a,n);a>>>=0;const e=pu8.indexOf(10,a);return wr(p,a,e>=0&&e<a+n?e-a+1:n);},
'I$Seek':(p,o,w)=>K.k_seek(pid,p,o,w),'I$Delete':(n,m)=>{str(n);return end(K.k_delete(pid,m&4));},'I$MakDir':n=>{str(n);return end(K.k_makdir(pid));},'I$ChgDir':(n,m)=>{str(n);return end(K.k_chgdir(pid,m&4));},
'I$GetStt':(p,c,b)=>{const r=K.k_getstt(pid,p,c);if(r>=0&&b)out(b,c===15?40:c===0?20:0);return end(r);},'I$SetStt':(p,c,v)=>end(K.k_setstt(pid,p,c,v)),
'I$Stat':(n,m,b)=>{str(n);const r=K.k_stat(pid,m&4);if(r>=0)out(b,40);return end(r);},'I$Attr':(n,a)=>{str(n);return K.k_setattr(pid,a);},'I$Rename':(a,b)=>{str(b,str(a));return end(K.k_rename(pid));},
'I$Pipe':a=>{chk(a,8);const r=K.k_pipe(pid);if(r<0)return r;pi32[a>>2]=r&255;pi32[(a>>2)+1]=r>>8;return 0;},
'F$Fork':(m,q,n,k)=>{n=forkargs(m,q,n);now();const r=K.k_fork(pid,n,k);if(Atomics.load(ki32,K.k_want()>>2)>0)post({t:'want'});return end(r);},
'F$Chain':(m,q,n,k)=>{n=forkargs(m,q,n);const r=K.k_chain(pid,n,k);if(r<0)return r;chain=1;throw EXIT;},
'F$Wait':a=>{const r=K.k_wait(pid);if(r<0)return end(r);if(a){chk(a,4);pi32[a>>2]=r>>8;}return end(r&255);},'F$Exit':s=>quit(s),
'F$Send':(p,s)=>{const r=K.k_send(pid,p,s);if(r>=0&&s!==1)post({t:'sig'});return end(r);},'F$Icpt':f=>{K.k_icpt(pid,f);return 0;},'F$Sleep':ms=>end(K.k_sleep(pid,ms)),'F$ID':()=>end(pid),'F$SPrior':(p,v)=>K.k_setprio(pid,p,v),
'F$Time':()=>Date.now(),'F$Tick':()=>performance.now(),'F$TZ':()=>-new Date().getTimezoneOffset(),'F$Parm':(a,n)=>{const l=ki32[P+52>>2];if(a){n=Math.min(n,l);chk(a,n);pu8.set(parm.subarray(0,n),a>>>0);}return l;},
'F$GPrDsc':(p,b)=>{if(p>>>0>=64||!ki32[PR+p*PS>>2])return-224;chk(b,PS);pu8.set(ku8.subarray(PR+p*PS,PR+p*PS+PS),b>>>0);return 0;},'F$GModDr':(b,n)=>{const c=K.k_mods(pid),m=Math.min(c*68,n);out(b,m);return c;},'F$GInfo':b=>{K.k_diskinfo(pid);out(b,64);return 0;},
'F$Link':n=>{str(n);const k=K.k_link(pid,1);return end(k<0?k:link(k));},'F$Load':n=>{str(n);return end(K.k_load(pid));},'F$UnLink':k=>{const l=links.get(k);if(l&&!--l.n){links.delete(k);K.k_unlink(pid,k);return 0;}return l?0:-221;},'F$UnLoad':n=>{str(n);return end(K.k_unlink(pid,-1));},
'F$Entry':(k,n)=>{const l=links.get(k);if(!l)return-221;const s=jstr(n);let e=l.ent.get(s);if(!e){const f=l.I.exports[s];if(typeof f!=='function')return-221;const T=inst.exports.__indirect_function_table;e=T.grow(1);T.set(e,f);l.ent.set(s,e);}return e;},
'F$CRC':(a,n)=>{chk(a,n);let c=~0;for(let i=0;i<n;i+=65536){const m=Math.min(65536,n-i);ku8.set(pu8.subarray((a>>>0)+i,(a>>>0)+i+m),XB);c=K.k_crcs(c,XB,m);}return~c;},
'F$CpyMem':(p,f,n,a)=>{n=Math.min(n>>>0,65536);f>>>=0;chk(a,n);if(p===0){if(f>=ku8.length)return 0;n=Math.min(n,ku8.length-f);pu8.set(ku8.subarray(f,f+n),a>>>0);return n;}if(p<0){const m=K.k_modinfo(-1-p);if(!ki32[m>>2])return-221;const b=ki32[m+4>>2]>>>0,z=ki32[m+8>>2];if(f>=z)return 0;n=Math.min(n,z-f);pu8.set(ku8.subarray(b+f,b+f+n),a>>>0);return n;}
if(p===pid){rp();if(f>=pu8.length)return 0;n=Math.min(n,pu8.length-f);pu8.copyWithin(a>>>0,f,f+n);return n;}if(p>=64||ki32[PR+p*PS>>2]!==2)return-224;Atomics.store(rpc,id,-1);post({t:'cpy',w:id,pid:p,from:f,n,to:XB});Atomics.wait(rpc,id,-1);const r=Atomics.load(rpc,id);if(r>0)out(a,r);return end(r);},
};
let PR,PS,parm;
const err=s=>{const b=text.encode(s);ku8.set(b,XB);K.k_write(pid,2,b.length);};
function run(p){pid=p;P=PR+p*PS;XB=K.k_xbuf(p)>>>0;chain=null;ki32[P+84>>2]=id;let st=0,big=false;
do{chain=null;EXIT.status=0;links=new Map();const pl=ki32[P+52>>2];parm=ku8.slice(XB,XB+pl);let name='';for(let i=P+92;ku8[i];i++)name+=String.fromCharCode(ku8[i]);
try{const c=module_(ki32[P+8>>2]),need=c.mem+(ki32[P+56>>2]+63>>6);if(mem&&pu8.length<=2<<20){rp();pu8.fill(0);if(pu8.length<need*65536)mem.grow(need-pu8.length/65536);}else{mem=new WebAssembly.Memory({initial:need,maximum:NODE?16384:maxp,shared:true});post({t:'mem',w:id,mem});}rp();
inst=new WebAssembly.Instance(c.mod,{env:{memory:mem},os9:sys,math:Math});inst.exports._start();st=0;}
catch(e){if(e===EXIT)st=EXIT.status;else{const m=String(e.message||e);st=e instanceof Fault||/memory|bounds/i.test(m)&&!/table/i.test(m)?102:/divi|remainder|unrepresentable|overflow/i.test(m)&&!/stack/i.test(m)?105:/stack|recursion/i.test(m)?106:/unreachable/i.test(m)?104:103;err(`${name}: ${e instanceof WebAssembly.CompileError||e instanceof WebAssembly.LinkError?'cannot start - ':''}${m}\n`);}}
for(const k of links.keys())K.k_unlink(pid,k);inst=null;links=null;}while(chain);
now();big=mem&&mem.buffer.byteLength>16<<20;K.k_exit(p,st,big?0:1);return big;}
let maxp=16384;
function boot(d){id=d.id;kmem=d.kmem;rpc=new Int32Array(d.rpc);maxp=d.maxp;K=new WebAssembly.Instance(d.kmod,{env:{memory:kmem}}).exports;K.__stack_pointer.value=K.k_stack(id);rk();PR=K.k_procs()>>>0;PS=K.k_psize();for(const[c,m]of d.mods||[])cache.set(c,m);K.k_newworker();post({t:'up',w:id});for(;;)if(run(K.k_getwork())){post({t:'done',w:id});if(!NODE)self.close();return;}}
if(NODE){const{parentPort}=await import('node:worker_threads');post=m=>parentPort.postMessage(m);parentPort.once('message',boot);}else{post=m=>self.postMessage(m);self.onmessage=e=>boot(e.data);}
