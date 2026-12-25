// SF2 の録音を FLAC (RFC 9639) に詰める:  node sf2flac.mjs in.sf2 out [最長の秒数] [loop]    loop を付けると、くり返しの場所を残す
// out.flac = 録音 (ふつうの FLAC)、out.sfh = 録音を除いた SF2 (先頭 4 バイトが、録音の前の部分の長さ)
import fs from 'node:fs';import{Worker,isMainThread,parentPort,workerData}from'node:worker_threads';import os from'node:os';import{pathToFileURL,fileURLToPath}from'node:url';
const BS=4096;
const c8=new Uint8Array(256),c16=new Uint16Array(256);for(let i=0;i<256;i++){let a=i;for(let k=0;k<8;k++)a=a&128?(a<<1)^7:a<<1;c8[i]=a;a=i<<8;for(let k=0;k<8;k++)a=a&0x8000?(a<<1)^0x8005:a<<1;c16[i]=a;}
class Bits{constructor(){this.b=new Uint8Array(BS*4);this.n=0;this.a=0;this.k=0;}put(v,n){while(n>0){const t=Math.min(n,8-this.k);this.a=(this.a<<t)|((v>>>(n-t))&((1<<t)-1));this.k+=t;n-=t;if(this.k===8){this.b[this.n++]=this.a;this.a=0;this.k=0;}}}un(q){while(q>=16){this.put(0,16);q-=16;}this.put(1,q+1);}pad(){if(this.k)this.put(0,8-this.k);}}
const win=n=>Float64Array.from({length:n},(_,i)=>{const p=n*.1,x=i<p?i/p:i>=n-p?(n-1-i)/p:1;return .5-.5*Math.cos(Math.PI*x);});
function rice(r,o,n){let best=null;for(let po=0;po<=6;po++){if((n>>po)<<po!==n||(n>>po)<=o)break;let bits=6;const ks=[];for(let p=0;p<1<<po;p++){const a=p?p*(n>>po):o,b=(p+1)*(n>>po);let s=0;for(let i=a;i<b;i++)s+=r[i]<0?-2*r[i]-1:2*r[i];let m=Infinity,mk=0;const g=Math.max(0,Math.floor(Math.log2(s/(b-a)+1e-9)));for(let k=Math.max(0,g-1);k<=Math.min(14,g+1);k++){let t=(b-a)*(k+1);for(let i=a;i<b;i++)t+=(r[i]<0?-2*r[i]-1:2*r[i])>>>k;if(t<m)m=t,mk=k;}bits+=m+4;ks.push(mk);}if(!best||bits<best.bits)best={bits,po,ks};}return best;}
function frame(x,no,W){const n=x.length,w=new Bits();w.put(0x3ffe,14);w.put(0,2);w.put(n===BS?12:7,4);w.put(9,4);w.put(0,4);w.put(4,3);w.put(0,1);
if(no<128)w.put(no,8);else if(no<2048){w.put(0xc0|no>>6,8);w.put(0x80|no&63,8);}else{w.put(0xe0|no>>12,8);w.put(0x80|no>>6&63,8);w.put(0x80|no&63,8);}
if(n!==BS)w.put(n-1,16);let c=0;for(let i=0;i<w.n;i++)c=c8[c^w.b[i]];w.put(c,8);
let or=0,same=true;for(let i=0;i<n;i++){or|=x[i];if(x[i]!==x[0])same=false;}
if(same){w.put(0,8);w.put(x[0]&0xffff,16);}else{let wb=0;while(!(or>>wb&1))wb++;const y=wb?x.map(v=>v>>wb):x,bps=16-wb;
let best=null;const O=12;{const r=new Int32Array(n);for(let i=2;i<n;i++)r[i]=y[i]-2*y[i-1]+y[i-2];const e=rice(r,2,n);best={r,...e,o:2,fixed:1,tot:e.bits+2*bps};}
if(n>64){const wn=n===BS?W:win(n),z=new Float64Array(n);for(let i=0;i<n;i++)z[i]=y[i]*wn[i];const ac=[];for(let l=0;l<=O;l++){let s=0;for(let i=l;i<n;i++)s+=z[i]*z[i-l];ac.push(s);}ac[0]*=1+1e-9;let a=[],err=ac[0];
for(let i=0;i<O&&err>0;i++){let k=ac[i+1];for(let j=0;j<i;j++)k-=a[j]*ac[i-j];k/=err;const b=a.slice();for(let j=0;j<i;j++)b[j]=a[j]-k*a[i-1-j];b[i]=k;a=b;err*=1-k*k;const o=i+1;if(o!==4&&o!==8&&o!==12)continue;
const P=14,mx=Math.max(...a.map(Math.abs)),sh=Math.max(0,Math.min(15,P-1-Math.ceil(Math.log2(mx+1e-12))));let q=[],e2=0;for(const v of a){const t=v*(1<<sh)+e2,u=Math.max(-8192,Math.min(8191,Math.round(t)));e2=t-u;q.push(u);}
const r=new Int32Array(n);let bad=false;for(let i2=o;i2<n;i2++){let s=0;for(let j=0;j<o;j++)s+=q[j]*y[i2-1-j];if(Math.abs(s)>2**31)bad=true;r[i2]=y[i2]-(s>>sh);}if(bad)continue;const e=rice(r,o,n),tot=e.bits+o*(bps+P)+9;if(tot<best.tot)best={r,...e,o,q,sh,P,tot};}}
if(best.tot>=n*bps){w.put(2|(wb?1:0),8);if(wb)w.un(wb-1);for(const v of y)w.put(v&((1<<bps)-1),bps);}
else{w.put(((best.fixed?8+best.o:32+best.o-1)<<1)|(wb?1:0),8);if(wb)w.un(wb-1);for(let i=0;i<best.o;i++)w.put(y[i]&((1<<bps)-1),bps);if(!best.fixed){w.put(best.P-1,4);w.put(best.sh,5);for(const v of best.q)w.put(v&((1<<best.P)-1),best.P);}
w.put(0,2);w.put(best.po,4);best.ks.forEach((k,p)=>{w.put(k,4);const a=p?p*(n>>best.po):best.o,b=(p+1)*(n>>best.po);for(let i=a;i<b;i++){const u=best.r[i]<0?-2*best.r[i]-1:2*best.r[i];w.un(u>>>k);w.put(u&((1<<k)-1),k);}});}}
w.pad();c=0;for(let i=0;i<w.n;i++)c=((c<<8)&0xffff)^c16[(c>>8)^w.b[i]];w.put(c,16);return w.b.slice(0,w.n);}
// 録音の雑音より小さい桁を落とす (大きい音の間だけ。聞こえない大きさ)
function shape(x){let s=0;for(const v of x)s+=v*v;const rms=Math.sqrt(s/x.length),st=rms/2000*3.46;let k=Math.max(0,Math.min(5,Math.floor(Math.log2(st+1e-9))));if(!k)return x;const h=1<<(k-1);let e=0;return x.map(v=>{const t=Math.max(-32768,Math.min(32767-(1<<k),Math.round((v+h)>>k<<k)));return t;});}
if(!isMainThread){const{sab,jobs,first}=workerData,all=new Int16Array(sab),W=win(BS);let raw=0;for(const[no,a,n]of jobs){let x=Int32Array.from(all.subarray(a,a+n));x=shape(x);all.set(x,a);parentPort.postMessage([no,frame(x,no,W)]);}parentPort.postMessage(null);}
else{const[inp,out,MAX='12',LOOP]=process.argv.slice(2),b=fs.readFileSync(inp),id=o=>b.toString('latin1',o,o+4),C={};
(function walk(o,e){while(o+8<=e){const t=id(o),n=b.readUInt32LE(o+4);if(t==='RIFF'||t==='LIST'){C[t+id(o+8)]=[o,n];walk(o+12,o+8+n);}else C[t]=[o+8,n];o+=8+n+(n&1);}})(0,b.length);
const src=new Int16Array(b.buffer.slice(b.byteOffset+C.smpl[0],b.byteOffset+C.smpl[0]+C.smpl[1])),[so,sn]=C.shdr,seg=[];let total=0;
for(let o=so;o<so+sn-46;o+=46){const st=b.readUInt32LE(o+20),en=b.readUInt32LE(o+24),r=b.readUInt32LE(o+36);const lim=Math.round(MAX*r),n=Math.min(en-st,lim);seg.push({o,st,n,cut:en-st>n,r});total+=n;}
// SF2 の決まりで、録音の後ろに 46 以上の 0 を置く
const pads=seg.map(s=>s.n+64);const T=pads.reduce((a,c)=>a+c,0),sab=new SharedArrayBuffer(T*2),all=new Int16Array(sab);let p=0;const nb=Buffer.from(b);
for(const s of seg){const f=LOOP?1:Math.min(s.n,s.cut?3*s.r:Math.round(.05*s.r));for(let i=0;i<s.n;i++){const left=s.n-i,g=left<f?.5-.5*Math.cos(Math.PI*left/f):1;all[p+i]=Math.round(src[s.st+i]*g);}nb.writeUInt32LE(p,s.o+20);nb.writeUInt32LE(p+s.n,s.o+24);const ls=LOOP?b.readUInt32LE(s.o+28)-s.st:0,le=LOOP?b.readUInt32LE(s.o+32)-s.st:s.n-1;nb.writeUInt32LE(p+ls,s.o+28);nb.writeUInt32LE(p+le,s.o+32);p+=s.n+64;}
const jobs=[];for(let a=0,no=0;a<T;a+=BS,no++)jobs.push([no,a,Math.min(BS,T-a)]);const fr=new Array(jobs.length),N=Math.min(6,os.cpus().length);
await Promise.all(Array.from({length:N},(_,k)=>new Promise((ok,ng)=>{const w=new Worker(fileURLToPath(import.meta.url),{workerData:{sab,jobs:jobs.filter((_,i)=>i%N===k)}});w.on('message',m=>m?fr[m[0]]=m[1]:ok());w.on('error',ng);})));
const si=Buffer.alloc(42);si.write('fLaC');si[4]=0x80;si[7]=34;si.writeUInt16BE(BS,8);si.writeUInt16BE(BS,10);const R=44100;si[18]=R>>12;si[19]=R>>4&255;si[20]=(R&15)<<4|0<<1|0;si[21]=15<<4;si.writeUInt32BE(T,22);
fs.writeFileSync(out+'.flac',Buffer.concat([si,...fr]));
const[ro]=C.RIFFsfbk,[lo]=C.LISTsdta,d=T*2-C.smpl[1];nb.writeUInt32LE(nb.readUInt32LE(ro+4)+d,ro+4);nb.writeUInt32LE(nb.readUInt32LE(lo+4)+d,lo+4);nb.writeUInt32LE(T*2,C.smpl[0]-4);
const head=nb.subarray(0,C.smpl[0]),tail=nb.subarray(C.smpl[0]+C.smpl[1]+(C.smpl[1]&1)),h=Buffer.alloc(4);h.writeUInt32LE(head.length);fs.writeFileSync(out+'.sfh',Buffer.concat([h,head,tail]));fs.writeFileSync(out+'.raw',Buffer.from(sab));
const z=fs.statSync(out+'.flac').size;console.log('録音',T,'点',(T/R).toFixed(0)+'秒','FLAC',z,(z*8/T).toFixed(2),'bit/点','sfh',head.length+tail.length);}
