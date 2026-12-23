import {Machine} from '../machine.js';import fs from 'node:fs';import {Worker} from 'node:worker_threads';
const R=new URL('../',import.meta.url);
export const boot=(o={})=>{const m=new Machine({kmod:new WebAssembly.Module(fs.readFileSync(new URL('kernel.wasm',R))),disk:fs.readFileSync(new URL('disk.bin',R)),diskMB:256,spawn(){const w=new Worker(new URL('proc.js',R));w.on('message',d=>w.onmessage({data:d}));w.on('error',e=>console.log('worker',e));return w;},...o});m.format();m.install(true);m.mount();m.resize(0,o.cols??80,o.rows??25);m.start(0);m.iv=setInterval(()=>m.tick(),16);return m;};
export const sleep=ms=>new Promise(r=>setTimeout(r,ms));
// シェルの入力待ちになるまで待つ
export const ready=async(m,t=0,max=20000)=>{const t0=Date.now();for(;;){await sleep(8);const x=m.term(t);const l=x.used?m.line(t,x.y,x):'';if(/^neo9:.*\$$/.test(l)||/^neo9:.*\$ $/.test(l))return true;if(Date.now()-t0>max)return false;}};
export const cmd=async(m,s,max)=>{await ready(m);m.key(0,s+'\r');await sleep(15);const ok=await ready(m,0,max);const all=m.text(0,900).split('\n');let i=all.length-1;i--;while(i>=0&&!/^neo9:[^ ]*\$ /.test(all[i]))i--;const r=all.slice(i+1,-1).join('\n');return ok?r:r+'\n<<TIMEOUT>>\n'+all.at(-1);};
