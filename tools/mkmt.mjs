// スレッド (cc -pthread) の部品をまとめる: node tools/mkmt.mjs <wasi-sdk 32 を展開した場所>  → cc/mt.pkg.gz
// 見出しは cc.pkg.gz のものと同じなので、違うもの (__config_site) とライブラリーだけを入れる
import fs from 'node:fs';import os from 'node:os';import path from 'node:path';import {execFileSync} from 'node:child_process';import {gunzipSync,gzipSync,crc32} from 'node:zlib';
const sdk=path.resolve(process.argv[2]),root=path.resolve(import.meta.dirname,'..');process.chdir(root);const VER='32.0-2',B='LIB/cc/mt';
const sys=sdk+'/share/wasi-sysroot',L=sys+'/lib/wasm32-wasip1-threads/',t=fs.mkdtempSync(path.join(os.tmpdir(),'n9mt-')),files=[];
const dir=n=>files.push({n,a:0x80}),add=(n,b)=>files.push({n,a:0x0b,b});for(const d of['LIB','LIB/cc',B,B+'/include',B+'/lib',B+'/LICENSES'])dir(d);
add(B+'/include/__config_site',fs.readFileSync(sys+'/include/wasm32-wasip1-threads/c++/v1/__config_site'));
const strip=f=>{const o=path.join(t,path.basename(f));execFileSync(sdk+'/bin/llvm-objcopy',['--strip-debug',f,o]);return fs.readFileSync(o);};
for(const f of['crt1.o','libc.a','libc++.a','libc++abi.a','libsetjmp.a','libdl.a','libwasi-emulated-signal.a','libwasi-emulated-process-clocks.a','libwasi-emulated-getpid.a','libwasi-emulated-mman.a','libc-printscan-long-double.a'])add(`${B}/lib/${f}`,strip(L+f));
for(const f of['libm.a','librt.a'])add(`${B}/lib/${f}`,fs.readFileSync(L+f));
// libpthread.a は元は空。足りないもの (lib/mt.c) を入れる
execFileSync(sdk+'/bin/clang',['--target=wasm32-wasip1-threads','-pthread','-O2','-Wno-incompatible-library-redeclaration','-c','-o',t+'/mt.o','lib/mt.c']);execFileSync(sdk+'/bin/llvm-ar',['rcs',t+'/libpthread.a',t+'/mt.o']);add(B+'/lib/libpthread.a',fs.readFileSync(t+'/libpthread.a'));
add(B+'/lib/libclang_rt.builtins.a',strip(sdk+'/lib/clang/22/lib/wasm32-unknown-wasip1-threads/libclang_rt.builtins.a'));
{const b=gunzipSync(fs.readFileSync('cc/cc.pkg.gz')),n=b.readUInt32LE(4),h=JSON.parse(b.subarray(8,8+n));for(const f of h.files)if(/^LIB\/cc\/LICENSES\/(llvm|wasi)/.test(f.n))add(`${B}/LICENSES/${path.basename(f.n)}`,Buffer.from(b.subarray(8+n+f.o,8+n+f.o+f.s)));}
add(B+'/version',Buffer.from(VER));
let at=0;const head=files.map(f=>{const o={n:f.n,a:f.a,s:f.b?.length??0,o:at};at+=o.s;return o;}),body=Buffer.concat(files.filter(f=>f.b).map(f=>f.b)),j=Buffer.from(JSON.stringify({ver:crc32(body).toString(16),files:head})),l=Buffer.alloc(8);l.write('N9DK');l.writeUInt32LE(j.length,4);
fs.writeFileSync('cc/mt.pkg.gz',gzipSync(Buffer.concat([l,j,body]),{level:9}));fs.rmSync(t,{recursive:true});console.log(files.length,'files',at,'bytes →',fs.statSync('cc/mt.pkg.gz').size);
