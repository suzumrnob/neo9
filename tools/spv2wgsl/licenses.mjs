// spv2wgsl.wasm に入る部品の条件の文書を集める: RUSTC=... node tools/spv2wgsl/licenses.mjs Cargo.toml のある場所 → tools/spv2wgsl/LICENSES.txt
// どの部品も、MIT で使えるものは MIT で、そうでないものは書いてある条件で使う
import fs from'fs';import os from'os';import path from'path';import{execFileSync}from'child_process';
const at=process.argv[2],here=path.dirname(new URL(import.meta.url).pathname),reg=os.homedir()+'/.cargo/registry/src/',R=reg+fs.readdirSync(reg)[0]+'/';
const L=[...new Set(execFileSync('cargo',['tree','-e','normal,no-proc-macro','--target','wasm32-wasip1','--prefix','none','-f','{p}|{l}|{r}'],{cwd:at,encoding:'utf8'}).split('\n').map(s=>s.replace(' (*)','')).filter(s=>s&&!s.startsWith('spv2wgsl')))].sort();
const T=new Map();let head='spv2wgsl.wasm は、次の部品から作りました (どれも変更なし)。\n\n';
for(const l of L){const[p,lic,url]=l.split('|'),[n,v]=p.split(' '),d=R+n+'-'+v.slice(1)+'/',F=fs.readdirSync(d),f=F.find(x=>/^LICENSE[-.]MIT/.test(x))??F.find(x=>/^LICENSE/.test(x));head+=`${n} ${v}  ${lic}  ${url}\n`;
const t=f?fs.readFileSync(d+f,'utf8').trim():'(文書の付いていない部品。Apache License 2.0。全文はこのパッケージの LICENSE と同じ)';T.set(t,[...(T.get(t)??[]),n+' '+v]);}
head+='Rust の標準ライブラリー 1.97  MIT OR Apache-2.0  https://github.com/rust-lang/rust\nwasi-libc  Apache-2.0 WITH LLVM-exception OR Apache-2.0 OR MIT (musl の部分は MIT)  https://github.com/WebAssembly/wasi-libc\n';
const mit=[...T.keys()].find(t=>/^Permission is hereby granted/m.test(t)),body=mit.slice(mit.indexOf('Permission is hereby'));T.set('Copyright (c) The Rust Project Contributors\n\n'+body,['Rust の標準ライブラリー']);
T.set(fs.readFileSync(here+'/../../LICENSES/wasi-libc-MIT.txt','utf8').trim()+'\n\n'+fs.readFileSync(here+'/../../LICENSES/wasi-libc-musl-COPYRIGHT.txt','utf8').trim(),['wasi-libc']);
fs.writeFileSync(here+'/LICENSES.txt',head+[...T].map(([t,n])=>`\n${'='.repeat(70)}\n${n.join(', ')}\n${'='.repeat(70)}\n${t}\n`).join(''));console.log(L.length,'個',T.size,'種の文書');
