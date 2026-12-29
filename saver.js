// ディスクの保存係 (Web Worker)。ディスクはカーネルのメモリーにあり、変わったブロックだけを OPFS のファイルへ書き出す
let h=null,K,kmem,disk0,dirty,busy=false;
// 読み直しのとき、前の画面がディスクを手放すまでに時間がかかることがある (遅い USB で書き終わるのを待つなど)。ほかの画面が本当に開いているかは、
// 尋ねて返事があるかで見分ける。返事があればすぐにあきらめ、なければ 20 秒まで待つ
const talk=typeof BroadcastChannel==='undefined'?null:new BroadcastChannel('neo9-h0');let heard=0;if(talk)talk.onmessage=e=>{if(e.data==='who'){if(h)talk.postMessage('me');}else heard=Date.now();};
const open=async()=>{const d=await navigator.storage.getDirectory(),f=await d.getFileHandle('neo9-h0.img',{create:true}),t0=Date.now();for(let i=0;;i++)try{h=await f.createSyncAccessHandle();return;}catch(e){const t=Date.now();if(!/NoModification|InvalidState/.test(e.name)&&i>=8||i>=8&&t-heard<400||t-t0>20000)throw e;talk?.postMessage('who');await new Promise(r=>setTimeout(r,150));}};
const save=()=>{if(!h)return 0;kmem.grow(0);const I=new Int32Array(kmem.buffer),U=new Uint8Array(kmem.buffer);let any=false;for(let i=0;i<8192;i++)if(I[dirty+i]){any=true;break;}if(!any)return 0;
// 途中で閉じられても壊れにくい順に書く: 空き表、ほかのブロック、最後に見出し (0 番)
const runs=[],last=[];let n=0;K.k_lockw();try{const end=(U.length-disk0)>>>12;const add=k=>{if(k>=end)return;const l=runs[runs.length-1];if(!k)last.push({at:0,n:1});else if(l&&l.at+l.n===k)l.n++;else runs.push({at:k,n:1});n++;},map=I[(disk0>>2)+5],mn=I[(disk0>>2)+6];for(let k=map;k<map+mn&&k<262144;k++)if(I[dirty+(k>>5)]>>>(k&31)&1){I[dirty+(k>>5)]&=~(1<<(k&31));add(k);}
for(let i=0;i<8192&&n<4096;i++){let v=I[dirty+i];if(!v)continue;I[dirty+i]=0;for(let b=0;b<32;b++)if(v>>>b&1)add(i*32+b);}if(n>=4096&&!last.length&&I[dirty]&1){I[dirty]&=~1;last.push({at:0,n:1});}runs.push(...last);for(const r of runs)r.d=U.slice(disk0+r.at*4096,disk0+(r.at+r.n)*4096);}finally{K.m_unlock();}
for(const r of runs)h.write(r.d,{at:r.at*4096});h.flush();return n;};
// 保存してある中身を、少しずつ共有メモリーへ。使っていない所は読まない (空き表が信用できないときは全部読む)
const load=()=>{const S=h.getSize(),U=new Uint8Array(kmem.buffer),C=1024,b=new Uint8Array(C*4096),rd=(at,n)=>{const v=b.subarray(0,n);for(let k=0;k<n;){const r=h.read(v.subarray(k),{at:at+k});if(!r)throw new Error('read');k+=r;}return v;};
U.set(rd(0,4096),disk0);const H=new Uint32Array(b.slice(0,32).buffer),N=H[2],root=H[4],map=H[5],mn=H[6];let M=null;if(N<=262144&&mn&&mn<=64&&(map+mn)*4096<=S&&mn*32768>=N){M=rd(map*4096,mn*4096).slice();const on=k=>M[k>>3]>>(k&7)&1;let ok=on(0)&&on(root);for(let i=0;i<mn;i++)ok&&=on(map+i);if(!ok)M=null;}
for(let k=1;k*4096<S;){const e=Math.min((Math.floor(k/C)+1)*C,Math.ceil(S/4096));let use=!M;if(M)for(let i=k>>3;i<=e-1>>3;i++)if(M[i]){use=true;break;}if(use)U.set(rd(k*4096,Math.min(e*4096,S)-k*4096),disk0+k*4096);k=e;}};
const loop=()=>{let n=0;try{do{n=save();if(n)postMessage({t:'saved',n});}while(n>=4096);}catch(e){postMessage({t:'fail',m:String(e.message||e)});return;}setTimeout(loop,200);};
onmessage=async e=>{const d=e.data;try{if(d.t==='open'){await open();const size=h.getSize(),b=new Uint8Array(Math.min(size,4096));h.read(b,{at:0});postMessage({t:'image',head:b.buffer,size},[b.buffer]);}
else if(d.t==='load'){kmem=d.kmem;kmem.grow(0);disk0=d.disk0;load();postMessage({t:'loaded'});}
else if(d.t==='run'){kmem=d.kmem;K=new WebAssembly.Instance(d.kmod,{env:{memory:kmem}}).exports;K.__stack_pointer.value=K.k_stack(65);disk0=d.disk0;dirty=K.k_dirty()>>2;if(d.fresh)h.truncate(0);loop();}
else if(d.t==='wipe'){h?.truncate(0);h?.flush();h?.close();h=null;postMessage({t:'wiped'});}}catch(x){postMessage({t:'fail',m:String(x.name+': '+x.message)});}};
