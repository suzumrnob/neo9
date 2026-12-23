// Goose のコンパイラーを neo9 用に組み立てる (goose.sh と gooseeh.sh と同じことを、cmake なしで、Windows でもできる):
//   node tools/goose.mjs 作業場所 wasi-sdkの場所
// 作業場所には goose/ = Goose のソース、llvm/ = LLVM 22.1 のソース (libcxx libcxxabi libunwind libc)。出来上がりは 作業場所/goose.wasm
import fs from 'node:fs';import path from 'node:path';import os from 'node:os';import {spawn,execFileSync} from 'node:child_process';import {fileURLToPath} from 'node:url';
const [E,SDK]=process.argv.slice(2).map(p=>path.resolve(p)),N=fileURLToPath(new URL('../',import.meta.url)),B=n=>path.join(SDK,'bin',n),L=E+'/llvm',G=E+'/goose',W=E+'/port',O=E+'/obj',V=SDK+'/share/wasi-sysroot/include/wasm32-wasip1/c++/v1';
const run=(c,a)=>new Promise((ok,ng)=>{const p=spawn(c,a);let s='';p.stderr.on('data',d=>s+=d);p.stdout.on('data',d=>s+=d);p.on('close',r=>r?ng(new Error(path.basename(a.find(x=>/\.(cpp|c|s)$/.test(x))||c)+'\n'+s.slice(0,3000))):ok());});
const newer=(o,l)=>fs.existsSync(o)&&l.every(f=>fs.statSync(f).mtimeMs<fs.statSync(o).mtimeMs);
const all=async j=>{const e=[];await Promise.all(Array.from({length:Math.max(2,Math.min(10,os.cpus().length-4))},async()=>{for(let f;f=j.shift();)await f().catch(x=>e.push(x.message));}));if(e.length){console.error(e.slice(0,4).join('\n----\n'),`\n${e.length} 個の失敗`);process.exit(1);}};
const ar=(o,l)=>{fs.rmSync(o,{force:true});fs.writeFileSync(o+'.rsp',l.map(x=>`"${x.replace(/\\/g,'/')}"`).join('\n'));execFileSync(B('llvm-ar'),['rcs',o,'@'+o+'.rsp']);};
const M='--target=wasm32-wasip1 -O2 -mbulk-memory -msign-ext -mnontrapping-fptoint -w'.split(' '),EH=['-fwasm-exceptions'];
// ----- 例外つきの libc++ (1 回だけ) -----
if(!fs.existsSync(E+'/eh/libc++.a')){fs.mkdirSync(E+'/eh/o',{recursive:true});const j=[],x=[],a=[];
const ops=L+'/libcxx/src/filesystem/operations.cpp';fs.writeFileSync(ops,fs.readFileSync(ops,'utf8').replace(/^#( *)define _LIBCPP_FILESYSTEM_USE_COPY_FILE_RANGE/m,'#$1define N9_NO_CFR'));
const I=['-nostdinc++','-isystem',V,'-I'+L+'/libcxx/src','-I'+L+'/libcxxabi/include','-I'+L+'/libc','-I'+L+'/libunwind/include'],C=[...M,...EH,'-std=c++2b','-fdeclspec','-DNDEBUG','-D_LIBCPP_BUILDING_LIBRARY','-D_LIBCPP_REMOVE_TRANSITIVE_INCLUDES','-D_WASI_EMULATED_SIGNAL','-D_WASI_EMULATED_PROCESS_CLOCKS'];
for(const d of['','filesystem/','ryu/'])for(const f of fs.readdirSync(L+'/libcxx/src/'+d))if(/\.cpp$/.test(f)&&f!=='new.cpp'){const o=`${E}/eh/o/x_${d.replace('/','_')}${f}.o`;x.push(o);j.push(()=>run(B('clang++'),[...C,'-DLIBCXX_BUILDING_LIBCXXABI',...I,'-c',L+'/libcxx/src/'+d+f,'-o',o]));}
for(const f of fs.readdirSync(L+'/libcxxabi/src'))if(/\.cpp$/.test(f)&&!/noexception/.test(f)){const o=`${E}/eh/o/a_${f}.o`;a.push(o);j.push(()=>run(B('clang++'),[...C,'-D_LIBCXXABI_BUILDING_LIBRARY','-DLIBCXXABI_USE_LLVM_UNWINDER','-DLIBCXXABI_SILENT_TERMINATE',...I,'-c',L+'/libcxxabi/src/'+f,'-o',o]));}
j.push(()=>run(B('clang'),[...M,...EH,'-fdeclspec','-DNDEBUG','-I'+L+'/libunwind/include','-D_LIBUNWIND_IS_NATIVE_ONLY','-D_LIBUNWIND_HAS_NO_THREADS','-c',L+'/libunwind/src/Unwind-wasm.c','-o',E+'/eh/uw.o']));
await all(j);ar(E+'/eh/libunwind.a',[E+'/eh/uw.o']);ar(E+'/eh/libc++abi.a',a);ar(E+'/eh/libc++.a',x);console.log('libc++',x.length,'libc++abi',a.length);}
// ----- Goose -----
fs.rmSync(W,{recursive:true,force:true});fs.cpSync(G+'/src',W,{recursive:true});fs.mkdirSync(O,{recursive:true});for(const[a,b]of[['jit.h','jit.h'],['n9process.cpp','process.cpp'],['n9progress.cpp','progress.cpp']])fs.copyFileSync(N+'goose/'+a,W+'/'+b);
execFileSync(process.execPath,[N+'goose/patch.mjs',W,G],{stdio:'inherit',env:{...process.env,GOOSE_PKGS:'gfx physics'}});
const D=['SIGNAL','MMAN','GETPID','PROCESS_CLOCKS'].map(x=>'-D_WASI_EMULATED_'+x),hs=fs.readdirSync(W).filter(f=>/\.h$/.test(f)).map(f=>fs.readFileSync(W+'/'+f,'utf8')).join('\0'),j=[];
// 中身が前と同じなら、前の .o をそのまま使う
const same=(o,s)=>{const k=o+'.src';if(fs.existsSync(o)&&fs.existsSync(k)&&fs.readFileSync(k,'utf8')===s)return true;fs.rmSync(o,{force:true});return false;};
const add=(f,s,c,a)=>{const o=O+'/'+f.replace(/\.\w+$/,'.o');if(!same(o,s))j.push(async()=>{await run(B(c),[...M,...D,...a,'-c',W+'/'+f,'-o',o]);fs.writeFileSync(o+'.src',s);});};
for(const f of['main.cpp','process.cpp','version.cpp','progress.cpp'])add(f,fs.readFileSync(W+'/'+f,'utf8')+hs,'clang++',['-std=c++20',...EH,'-nostdinc++','-isystem',V]);
add('shaderc.c',fs.readFileSync(W+'/shaderc.c','utf8'),'clang',['-mexception-handling','-mllvm','-wasm-enable-sjlj','-std=gnu11','-I'+G+'/third_party/cute_spirv']);
await all(j);execFileSync(B('clang'),['--target=wasm32-wasip1','-mexception-handling','-c',N+'goose/tag.s','-o',O+'/tag.o']);
execFileSync(B('clang++'),['--target=wasm32-wasip1','-O2','-s','-nostdlib++','-L'+E+'/eh',...['main','process','version','progress','shaderc','tag'].map(f=>`${O}/${f}.o`),'-lc++','-lc++abi','-lunwind','-lsetjmp','-lwasi-emulated-signal','-lwasi-emulated-mman','-lwasi-emulated-getpid','-lwasi-emulated-process-clocks','-Wl,-z,stack-size=8388608','-Wl,--wrap=getcwd','-o',E+'/goose.wasm'],{stdio:'inherit'});
console.log('goose.wasm',fs.statSync(E+'/goose.wasm').size);
