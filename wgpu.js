// GPU 係 (Web Worker)、WebGPU 版。プログラムが自分のメモリーの輪に書いた命令 (mods/wgpu.c) を読んで、ブラウザーの WebGPU に渡す。
// 1 つのプロセスに 1 つ。窓がなくても計算だけに使える
const Q=[];self.onmessage=e=>Q.push(e);const{WG}=await import('./wgops.js'+location.search);   // 版をそろえて読む。その間に届いた知らせは、とっておく
let gpu,ad,dev,mem,H,I,DV,U,ring,RM,gen=0,dead=0,over=0,tail=0,busy=0,waiting=0,lasty=0;
const M={sleep:5,swaps:6,shown:7,done:8,lost:12,frames:13,head:3,tail:4},O=[],SF=new Map(),CV=new Map(),dec=new TextDecoder(),enc=new TextEncoder();
const views=()=>{mem.grow?.(0);const b=mem.buffer;I=new Int32Array(b);U=new Uint8Array(b);DV=new DataView(b);};
const chkv=(a,n)=>{if((a>>>0)+n>U.length)views();};
// ----- C の構造体を、JavaScript の WebGPU の形に直す ----- b: 命令の先頭 (中の番地は、そこからの位置)
const str=(p,n)=>n?dec.decode(U.slice(p,p+n)):'';let B=0;const at=o=>B+o*4,u=(p)=>DV.getUint32(p,true),u64=p=>u(p)+u(p+4)*4294967296;
const SK=new Set(['label']),ZERO=new Set(['depthBias']);
const sd=(n,p)=>{const[z,F,ch]=WG.structs[n],o={};if(ch){const c=u(p);if(c){let q=at(c);o.$={};for(let k=0;q&&k<8;k++){const nm=WG.stype[u(q+4)];if(nm)o.$[nm]=sd(nm,q);const x=u(q);q=x?at(x):0;}}}
for(const[k,t,a,e,cn]of F){const q=p+a;let v;switch(t){case'u':v=u(q);if(v===0xffffffff)continue;break;case'i':v=DV.getInt32(q,true);break;case'h':v=DV.getUint16(q,true);break;case'f':v=DV.getFloat32(q,true);if(v!==v)continue;break;case'd':v=DV.getFloat64(q,true);break;case'b':v=!!u(q);break;case'q':v=u(q);if(v>1)continue;v=!!v;break;
case'U':v=u64(q);if(v>=2**63)continue;break;case'e':v=WG.enums[e]?.[u(q)];if(v==null)continue;break;case'o':v=u(q);if(!v)continue;v=O[v];break;case's':{const l=u(q+4);if(l===0xffffffff)continue;v=str(at(u(q)),l);if(!l&&k!=='code')continue;break;}
case'S':v=sd(e,q);break;case'P':{const x=u(q);if(!x)continue;v=sd(e,at(x));break;}case'A':{const x=u(q),n=u(p+cn),z=WG.structs[e][0];v=[];for(let i=0;i<n;i++)v.push(sd(e,at(x)+i*z));break;}case'O':{const x=u(q),n=u(p+cn);v=[];for(let i=0;i<n;i++)v.push(O[u(at(x)+i*4)]??null);break;}case'E':{const x=u(q),n=u(p+cn);v=[];for(let i=0;i<n;i++)v.push(WG.enums[e][u(at(x)+i*4)]);break;}case'V':continue;}o[k]=v;}
return FX[n]?FX[n](o,p):o;};
const cons=s=>{if(s.constants)s.constants=Object.fromEntries(s.constants.map(c=>[c.key,c.value]));return s;};
// 形が違うものだけ、手で直す
const FX={BindGroupLayoutEntry(o,p){const r={binding:o.binding,visibility:o.visibility};for(const[k,,a]of WG.structs.BindGroupLayoutEntry[1])if(o[k]&&typeof o[k]==='object'&&k!=='$'){const f=WG.structs[k==='buffer'?'BufferBindingLayout':k==='sampler'?'SamplerBindingLayout':k==='texture'?'TextureBindingLayout':'StorageTextureBindingLayout'][1][0];if(u(p+a+f[2]))r[k]=o[k];}return r;},
BindGroupEntry(o){return{binding:o.binding,resource:o.buffer?{buffer:o.buffer,offset:o.offset,...(o.size!==undefined&&{size:o.size})}:o.sampler??o.textureView};},
TexelCopyBufferInfo(o){return{...o.layout,buffer:o.buffer};},VertexState:cons,FragmentState:cons,ComputeState:cons,ColorTargetState(o){return o.format?o:null;},VertexBufferLayout(o){return o.attributes.length||o.arrayStride?o:null;},
RenderPipelineDescriptor(o){o.layout??='auto';o.vertex.buffers??=[];if(!o.primitive.stripIndexFormat)delete o.primitive.stripIndexFormat;return o;},ComputePipelineDescriptor(o){o.layout??='auto';return o;},
RenderPassColorAttachment(o){return o.view?o:null;},RenderPassDescriptor(o){if(o.$?.RenderPassMaxDrawCount)Object.assign(o,o.$.RenderPassMaxDrawCount);if(o.depthStencilAttachment){const d=o.depthStencilAttachment;d.stencilClearValue??=0;}return o;},
TextureDescriptor(o){if(o.$?.TextureBindingViewDimension)Object.assign(o,o.$.TextureBindingViewDimension);return o;},SamplerDescriptor(o){o.maxAnisotropy||=1;return o;}};
// ----- 知らせ ----- 使い方の間違いは、文にして書いておく。プログラムの側が、次に絵を出すときなどに受け取る
const ekind=e=>e instanceof GPUValidationError?2:e instanceof GPUOutOfMemoryError?3:4;
const EO=16+4096,seen=new Map();let epend='';const err=(t,k=2)=>{if(!H)return;t=String(t).trim();const c=(seen.get(t)??0)+1;seen.set(t,c);if(seen.size>500)seen.clear();if(c>2)return;   // 同じ間違いが毎コマ続いても、2 回まで
const p=hdr/4+EO;epend=Atomics.load(I,p)!==I[p+1]?epend+'\n'+t:t;const b=enc.encode(epend).subarray(0,8190);if(b.length>=8190)return;U.set(b,hdr+(EO+4)*4);U[hdr+(EO+4)*4+b.length]=0;I[p+2]=k;I[p+3]=b.length;Atomics.add(I,p,1);};
let hdr=0;const R=()=>hdr/4+16;
const fdone=(f,st)=>{if(!H)return;chkv(f,8);Atomics.store(I,(f>>2)+1,st);Atomics.store(I,f>>2,1);Atomics.notify(I,f>>2);};
const shown=()=>{Atomics.add(H,M.shown,1);Atomics.notify(H,M.shown);};
const lims=l=>{for(const[k,t,a]of WG.structs.Limits[1]){const v=l[k]??0,p=hdr+64+2048+a;if(t==='U'){DV.setUint32(p,v%4294967296,true);DV.setUint32(p+4,v/4294967296,true);}else DV.setUint32(p,Math.min(v,4294967294),true);}};
const FN=Object.fromEntries(Object.entries(WG.enums.FeatureName).map(([i,n])=>[n,+i]));
const T={
skip(){},sync(p){Atomics.store(H,M.done,I[p]);Atomics.notify(H,M.done);},
async info(p){if(I[p]){const f=I[p+1],i=await O[I[p]].getCompilationInfo(),e=i.messages.filter(m=>m.type==='error');if(e.length){const q=hdr/4+EO,b=enc.encode(e.map(m=>`${m.lineNum}:${m.linePos}: ${m.message}`).join('\n')).subarray(0,8190);U.set(b,hdr+(EO+4)*4);I[q+3]=b.length;}fdone(f,e.length?2:1);return;}
const r=R(),f=[...ad.features].map(n=>FN[n]).filter(Boolean);I[r+1]=f.length;f.forEach((v,i)=>{I[r+2+i]=v;});lims(ad.limits);const a=ad.info??{};['vendor','architecture','device','description'].forEach((k,i)=>{const b=enc.encode(a[k]||'').subarray(0,250);U.set(b,hdr+64+4096+i*256);U[hdr+64+4096+i*256+b.length]=0;});U[hdr+64+4096+1023]=gpu.getPreferredCanvasFormat()==='bgra8unorm'?0:1;},
async device(p){const r=R(),n=I[p+2],fs=[];for(let i=0;i<n;i++)fs.push(WG.enums.FeatureName[u(at(I[p+3])+i*4)]);const q={requiredFeatures:fs};if(I[p+4]){const l=sd('Limits',at(I[p+4]));delete l.$;for(const k in l)if(!l[k])delete l[k];q.requiredLimits=l;}
try{ad=await gpu.requestAdapter({powerPreference:'high-performance'})??ad;dev=await ad.requestDevice(q);}catch(e){err(e.message);I[r+1]=2;return;}O[I[p]]=dev;O[I[p+1]]=dev.queue;const D=dev;dev.onuncapturederror=e=>err(e.error.message,ekind(e.error));dev.lost.then(i=>{if(i.reason!=='destroyed'&&D===dev&&H){Atomics.store(H,M.lost,1);for(const k of[M.shown,M.done,M.tail])Atomics.notify(H,k);}});
I[r+1]=1;const f=[...dev.features].map(n=>FN[n]).filter(Boolean);I[r+2]=f.length;f.forEach((v,i)=>{I[r+3+i]=v;});lims(dev.limits);},
devdel(){dev?.destroy();dev=null;},
mkbuf(p){O[I[p]]=O[I[p+1]].createBuffer(sd('BufferDescriptor',at(I[p+2])));},
map(p){const b=O[I[p]],m=I[p+1],o=I[p+2]>>>0,n=I[p+3]>>>0,a=I[p+4]>>>0,f=I[p+5];if(m===1)b.mapAsync(1,o,n).then(()=>{chkv(a,n);U.set(new Uint8Array(b.getMappedRange(o,n)),a);b.unmap();fdone(f,1);},e=>{fdone(f,3);});else b._w=b.mapAsync(2,o,n).then(()=>{fdone(f,1);},()=>{fdone(f,3);});},
unmap(p){if(!I[p+1])return;const b=O[I[p]],o=I[p+2]>>>0,n=I[p+3]>>>0,a=I[p+4]>>>0,f=()=>{chkv(a,n);new Uint8Array(b.getMappedRange(o,n)).set(U.subarray(a,a+n));b.unmap();};if(b._w){const w=b._w;b._w=null;return w.then(f);}f();},
wbuf(p){const n=I[p+2]>>>0,a=I[p+4]?I[p+3]>>>0:at(I[p+3]);chkv(a,n);dev.queue.writeBuffer(O[I[p]],I[p+1]>>>0,U,a,n);},
wtex(p){const n=I[p+3]>>>0,a=I[p+5]?I[p+4]>>>0:at(I[p+4]);chkv(a,n);dev.queue.writeTexture(sd('TexelCopyTextureInfo',at(I[p])),U.subarray(a,a+n),sd('TexelCopyBufferLayout',at(I[p+1])),sd('Extent3D',at(I[p+2])));},
mkshader(p){const d=sd('ShaderModuleDescriptor',at(I[p+2]));O[I[p]]=O[I[p+1]].createShaderModule({label:d.label,code:d.$?.ShaderSourceWGSL?.code??''});},
mktex(p){O[I[p]]=O[I[p+1]].createTexture(sd('TextureDescriptor',at(I[p+2])));},mkview(p){O[I[p]]=O[I[p+1]].createView(I[p+2]?sd('TextureViewDescriptor',at(I[p+2])):undefined);},
work(p){const f=I[p];dev.queue.onSubmittedWorkDone().then(()=>fdone(f,1));},popscope(p){const f=I[p+1];O[I[p]].popErrorScope().then(e=>{if(e){const q=hdr/4+EO,b=enc.encode(e.message).subarray(0,8190);U.set(b,hdr+(EO+4)*4);I[q+3]=b.length;}fdone(f,e?ekind(e):1);},()=>fdone(f,1));},
pipeasync(p){const i=I[p],f=I[p+2],r=I[p+3],d=sd(r?'RenderPipelineDescriptor':'ComputePipelineDescriptor',at(I[p+4]));O[I[p+1]][r?'createRenderPipelineAsync':'createComputePipelineAsync'](d).then(x=>{O[i]=x;fdone(f,1);},e=>{err(e.message);fdone(f,3);});},
surf(p){SF.set(I[p],{win:I[p+1]});},
surfcfg(p){const s=SF.get(I[p]),c=CV.get(s.win);if(!c)return new Promise(r=>{need=()=>{need=null;r(T.surfcfg(p));};});const d=sd('SurfaceConfiguration',at(I[p+2]));s.cv=c;s.x??=c.getContext('webgpu');c.width=d.width;c.height=d.height;s.x.configure({device:dev,format:d.format,usage:16|2,alphaMode:'opaque'});s.t?.destroy();s.t=dev.createTexture({size:[d.width,d.height],format:d.format,usage:d.usage|1|16,viewFormats:d.viewFormats??[]});s.w=d.width;s.h=d.height;},
surfget(p){O[I[p]]=SF.get(I[p+1]).t;},
present(p){const s=SF.get(I[p]),n=dev.createCommandEncoder();n.copyTextureToTexture({texture:s.t},{texture:s.x.getCurrentTexture()},[s.w,s.h]);dev.queue.submit([n.finish()]);Atomics.add(H,M.frames,1);if(I[p+1]&&!over)return new Promise(r=>requestAnimationFrame(()=>{shown();r();}));shown();if(performance.now()-lasty>6)return new Promise(r=>setTimeout(r));},
del(p){O[I[p]]=undefined;SF.delete(I[p]);},destroy(p){O[I[p]]?.destroy?.();}};
let need=null;
// そのまま渡すだけの命令は、表から関数を作る
const fnc=([,m,ret,sp])=>{let w=ret?1:0;const a=[];for(const[,k,x]of sp.matchAll(/([oeuifUsOVDS])(?:\((\w+)\))?/g)){const q=`p+${w}`;switch(k){case'o':a.push(`(O[I[${q}]]??null)`);break;case'e':a.push(`E.${x}[I[${q}]]??undefined`);break;case'u':a.push(`I[${q}]>>>0`);break;case'i':a.push(`I[${q}]`);break;case'f':a.push(`DV.getFloat32((${q})*4,true)`);break;case'U':a.push(`N(${q})`);w++;break;case's':a.push(`str(at(I[${q}]),I[${q}+1])`);w++;break;case'S':a.push(`(I[${q}]?sd('${x}',at(I[${q}])):undefined)`);break;
case'O':a.push(`Array.from({length:I[${q}]},(_,i)=>O[I[at(I[${q}+1])/4+i]])`);w++;break;case'V':a.push(`Array.from({length:I[${q}]},(_,i)=>I[at(I[${q}+1])/4+i]>>>0)`);w++;break;case'D':a.push(`U.slice(at(I[${q}]),at(I[${q}])+I[${q}+1])`);w++;break;}w++;}
const self=a.shift();if(m==='setLabel')return`(p)=>{const o=${self};if(o)o.label=${a[0]};}`;return`(p)=>{${ret?'O[I[p]]=':''}${self}.${m}(${a.join(',')});}`;};
const N=p=>{const h=I[p+1]>>>0,v=(I[p]>>>0)+h*4294967296;return h===0xffffffff?undefined:v;},E=WG.enums;
const HN='skip sync device devdel queue mkbuf map unmap wbuf wtex mkshader mktex mkview work popscope pipeasync info surf surfcfg surfget present del destroy poll'.split(' ');
const TAB=[...HN.map(n=>T[n]??(()=>{})),...WG.ops.map(o=>eval(fnc(o)))],NM=[...HN,...WG.ops.map(o=>o[0])];
// ----- 命令を読む輪 ----- (gpu.js と同じ考え方)。答えを待つ命令は Promise を返し、終わるまで次を読まない
const pub=()=>{if(Atomics.load(H,M.tail)!==tail){Atomics.store(H,M.tail,tail);Atomics.notify(H,M.tail);}};
const ch=new MessageChannel(),soon=()=>ch.port2.postMessage(0);ch.port1.onmessage=()=>run();
function run(){if(dead||busy)return;lasty=performance.now();for(;;){let head=Atomics.load(H,M.head),n=0;if(Atomics.load(H,15)!==gen){dead=1;return;}
while(tail!==head){const i=ring+((tail>>>0)&RM),h=I[i],l=(h>>>10)+1;let r;B=i*4;try{r=TAB[h&1023](i+1);}catch(e){err(`${NM[h&1023]}: ${e.message}`);}if(r){busy=1;const go=()=>{busy=0;tail=(tail+l)|0;pub();run();};r.then(go,e=>{err(`${NM[h&1023]}: ${e?.message??e}`);go();});return;}tail=(tail+l)|0;if((n+=l)>65536){n=0;pub();}}pub();
if(over){dead=1;dev?.destroy();I=U=DV=H=mem=null;return;}
Atomics.store(H,M.sleep,1);if(Atomics.load(H,M.head)===head){if(performance.now()-lasty>8){Atomics.store(H,M.sleep,0);soon();return;}if(Atomics.wait(H,M.head,head,.3)==='timed-out'){if(Atomics.waitAsync){const w=Atomics.waitAsync(H,M.head,head,200);if(w.async){if(!waiting){waiting=1;w.value.then(()=>{waiting=0;if(!dead){Atomics.store(H,M.sleep,0);run();}});}return;}}else{Atomics.store(H,M.sleep,0);setTimeout(run,1);return;}}}Atomics.store(H,M.sleep,0);}}
const start=async d=>{gpu=navigator.gpu;ad=await gpu?.requestAdapter({powerPreference:'high-performance'});if(!ad)return postMessage({r:-208});mem=d.mem;views();hdr=d.hdr>>>0;H=new Int32Array(mem.buffer,hdr,16);ring=(H[1]>>>0)/4;RM=H[2]-1;gen=H[15];postMessage({r:0});run();};
self.onmessage=e=>{const d=e.data;if(d.end){over=1;if(!busy&&!dead&&H)run();}else if(d.canvas){CV.set(d.win,d.canvas);postMessage({win:d.win});need?.();}else start(d);};for(const e of Q)self.onmessage(e);
