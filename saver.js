// ディスクの保存係 (Web Worker)。ディスクはカーネルのメモリーにあり、変わったブロックだけを OPFS のファイルへ書き出す
let h=null,K,kmem,disk0,dirty,busy=false;
const open=async()=>{const d=await navigator.storage.getDirectory(),f=await d.getFileHandle('neo9-h0.img',{create:true});for(let i=0;;i++)try{h=await f.createSyncAccessHandle();return;}catch(e){if(i>=8)throw e;await new Promise(r=>setTimeout(r,150));}};
const save=()=>{if(!h)return 0;kmem.grow(0);const I=new Int32Array(kmem.buffer),U=new Uint8Array(kmem.buffer);let any=false;for(let i=0;i<8192;i++)if(I[dirty+i]){any=true;break;}if(!any)return 0;
const runs=[];let n=0;K.k_lockw();try{const end=(U.length-disk0)>>>12;for(let i=0;i<8192&&n<4096;i++){let v=I[dirty+i];if(!v)continue;I[dirty+i]=0;for(let b=0;b<32;b++)if(v>>>b&1){const k=i*32+b;if(k>=end)continue;const l=runs[runs.length-1];if(l&&l.at+l.n===k)l.n++;else runs.push({at:k,n:1});n++;}}for(const r of runs)r.d=U.slice(disk0+r.at*4096,disk0+(r.at+r.n)*4096);}finally{K.m_unlock();}
for(const r of runs)h.write(r.d,{at:r.at*4096});h.flush();return n;};
const loop=()=>{let n=0;try{do{n=save();if(n)postMessage({t:'saved',n});}while(n>=4096);}catch(e){postMessage({t:'fail',m:String(e.message||e)});return;}setTimeout(loop,200);};
onmessage=async e=>{const d=e.data;try{if(d.t==='open'){await open();const n=h.getSize(),b=new Uint8Array(n);h.read(b,{at:0});postMessage({t:'image',b:b.buffer},[b.buffer]);}
else if(d.t==='run'){kmem=d.kmem;K=new WebAssembly.Instance(d.kmod,{env:{memory:kmem}}).exports;K.__stack_pointer.value=K.k_stack(65);disk0=d.disk0;dirty=K.k_dirty()>>2;if(d.fresh)h.truncate(0);loop();}
else if(d.t==='wipe'){h?.truncate(0);h?.flush();h?.close();h=null;postMessage({t:'wiped'});}}catch(x){postMessage({t:'fail',m:String(x.name+': '+x.message)});}};
