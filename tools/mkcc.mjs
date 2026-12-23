// C コンパイラーの部品をまとめる: node tools/mkcc.mjs <@yowasp/clang を展開した場所>  → cc/clang-*.wasm.gz と cc/cc.pkg.gz
import fs from 'node:fs';import path from 'node:path';import {gzipSync} from 'node:zlib';import {execFileSync} from 'node:child_process';import os from 'node:os';import {crc32} from 'node:zlib';
const src=path.resolve(process.argv[2]),root=path.resolve(import.meta.dirname,'..');process.chdir(root);const VER='22.1.6-2';
const t=fs.mkdtempSync(path.join(os.tmpdir(),'n9cc-'));execFileSync('tar',['xf',src+'/gen/llvm-resources.tar','-C',t]);
fs.mkdirSync('cc',{recursive:true});
const w=fs.readFileSync(src+'/gen/llvm.core.wasm');fs.writeFileSync('cc/clang.wasm.gz',gzipSync(w,{level:9}));
const files=[],dirs=new Set();const dir=d=>{if(d==='.'||dirs.has(d))return;dir(path.dirname(d));dirs.add(d);files.push({n:d,a:0x80});};const add=(n,b)=>{dir(path.dirname(n));files.push({n,a:0x0b,b});};
// ほかの CPU 用の組み込み関数の見出しは要らない
const KEEP=/^(std.*|__std.*|__stdarg.*|__stddef.*|__float.*|float|limits|stdint|inttypes|iso646|tgmath|unwind|varargs|wasm_simd128|stdalign|stdatomic|stdbool|stdnoreturn|stdckdint|module)\.h$|^module\.modulemap$/;
const libc=new Set(fs.readdirSync(t+'/include/wasm32-wasip1'));const walk=(d,to)=>{for(const f of fs.readdirSync(d,{withFileTypes:true})){const p=d+'/'+f.name;if(f.isDirectory()){if(['__cxx03','experimental','sanitizer','fuzzer','xray','profile','openmp_wrappers','cuda_wrappers','llvm_libc_wrappers','llvm_offload_wrappers','ppc_wrappers','hlsl','zos_wrappers','orc'].includes(f.name)&&!to.includes('wasm32'))continue;walk(p,to+'/'+f.name);}else if(to!=='LIB/cc/include'||KEEP.test(f.name))add(to+'/'+f.name,fs.readFileSync(p));}};
walk(t+'/include','LIB/cc/include');
const L=t+'/lib/wasm32-wasip1/';for(const f of['crt1.o','libc.a','libm.a','libc++.a','libc++abi.a','libsetjmp.a','libpthread.a','librt.a','libdl.a','libwasi-emulated-signal.a','libwasi-emulated-process-clocks.a','libwasi-emulated-getpid.a','libwasi-emulated-mman.a','libc-printscan-long-double.a'])if(fs.existsSync(L+f))add('LIB/cc/lib/'+f,fs.readFileSync(L+f));
add('LIB/cc/lib/libclang_rt.builtins.a',fs.readFileSync(t+'/lib/wasm32-unknown-wasip1/libclang_rt.builtins.a'));add('LIB/cc/version',Buffer.from(VER));
let at=0;const head=files.map(f=>{const o={n:f.n,a:f.a,s:f.b?.length??0,o:at};at+=o.s;return o;}),body=Buffer.concat(files.filter(f=>f.b).map(f=>f.b)),j=Buffer.from(JSON.stringify({ver:crc32(body).toString(16),files:head})),l=Buffer.alloc(8);l.write('N9DK');l.writeUInt32LE(j.length,4);
fs.writeFileSync('cc/cc.pkg.gz',gzipSync(Buffer.concat([l,j,body]),{level:9}));fs.rmSync(t,{recursive:true});console.log(files.length,'files',at,'bytes →',fs.statSync('cc/cc.pkg.gz').size,'clang',fs.statSync('cc/clang.wasm.gz').size);
