// neo9 を組み立てる: カーネル (kernel.wasm) と、最初のディスクの中身 (disk.bin)
//   node tools/build.mjs   (clang と wasm-ld が要る。使うだけなら組み立ては不要)
import {execFileSync} from 'node:child_process';import fs from 'node:fs';import os from 'node:os';import path from 'node:path';import {crc32} from 'node:zlib';
const root=path.resolve(import.meta.dirname,'..'),tmp=fs.mkdtempSync(path.join(os.tmpdir(),'neo9-'));process.chdir(root);
const W='-Wall -Wno-parentheses -Wno-empty-body -Wno-dangling-else -Wno-unused-but-set-variable -Wno-missing-braces -Wno-misleading-indentation -Wno-logical-op-parentheses -Wno-shift-op-parentheses -Wno-bitwise-op-parentheses -Wno-unused-value'.split(' ');
const F='-matomics -mbulk-memory -msign-ext -mnontrapping-fptoint -msimd128 -ffreestanding -nostdlib'.split(' ');
const cc=a=>execFileSync('clang',[...F,...W,...a],{stdio:'inherit'});
cc(['--target=wasm32','-O3','-Wl,--no-entry,--import-memory,--shared-memory,--max-memory=4294967296,--export=__stack_pointer,--strip-all','-o','kernel.wasm','kernel/kernel.c']);
// モジュールの見出しを付ける: wasm の最初の区画 "neo9"
const HM=65-15;
export const module_=(wasm,name,{type=0x11,attr=0x81,ed=1,mem}={})=>{const u=new Uint8Array(wasm);const pay=1+4+HM;const o=Buffer.alloc(8+2+pay+u.length-8);o.set(u.subarray(0,8));o[8]=0;o[9]=pay;o[10]=4;o.write('neo9',11);const h=15;o.writeUInt16LE(0xcd87,h);o[h+2]=type;o[h+3]=attr;o[h+4]=ed;o.write(name,h+6);o.set(u.subarray(8),h+HM);o.writeUInt32LE(o.length,h+38);o.writeUInt32LE(mem,h+42);o.writeUInt32LE(crc32(o.subarray(h+HM)),h+46);return o;};
const pages=w=>{const i=WebAssembly.Module.imports(new WebAssembly.Module(w)).find(i=>i.kind==='memory');let u=new Uint8Array(w),p=8;const v=()=>{let r=0,h=0,b;do{b=u[p++];r|=(b&127)<<h;h+=7;}while(b&128);return r>>>0;};while(p<u.length){const id=u[p++],n=v(),e=p+n;if(id===2){let c=v();while(c--){let l=v();p+=l;l=v();p+=l;const k=u[p++];if(k===0)v();else if(k===1){p++;const f=u[p++];v();if(f&1)v();}else if(k===2){const f=u[p++],m=v();return m;}else p+=2;}}p=e;}return i?1:0;};
for(const f of['clib','os9lib','warm'])cc(['--target=wasm32','-O2','-ffunction-sections','-c','-Ilib','-Ilib/mini','-o',`${tmp}/${f}.o`,`lib/${f}.c`]);
cc(['--target=wasm32','-O2','-c','-o',tmp+'/n9end.o','lib/n9end.c']);
// 計算をする命令には「準備運動」を仕込む (lib/warm.c を、ここでは組み立て用の wasm として使う)
cc(['--target=wasm32','-O2','-Wl,--no-entry,--import-memory,--shared-memory,--max-memory=4294967296,--allow-undefined,--export=n9warm,--export=malloc','-o',tmp+'/mk.wasm',tmp+'/warm.o',tmp+'/clib.o',tmp+'/os9lib.o']);
const mk=(()=>{const mod=new WebAssembly.Module(fs.readFileSync(tmp+'/mk.wasm')),memory=new WebAssembly.Memory({initial:pages(fs.readFileSync(tmp+'/mk.wasm')),maximum:65536,shared:true}),im={env:{memory,main(){}}};for(const i of WebAssembly.Module.imports(mod))if(i.kind==='function')(im[i.module]??={})[i.name]=()=>0;return{x:new WebAssembly.Instance(mod,im).exports,memory};})();
const warm=w=>{const{x,memory}=mk,p=x.malloc(w.length),o=x.malloc(4);new Uint8Array(memory.buffer).set(w,p);const n=x.n9warm(p,w.length,o);if(!n)throw new Error('warm');const a=new DataView(memory.buffer).getUint32(o,true);return Buffer.from(new Uint8Array(memory.buffer).slice(a,a+n));},HOT=new Set(['bench','mandel']);
const files=[];const add=(n,data,attr)=>files.push({n,data:Buffer.from(data),attr});const dir=n=>files.push({n,attr:0x80});
for(const d of ['CMDS','SYS','DEFS','SOURCE','SAMPLES','USER'])dir(d);
for(const f of fs.readdirSync('cmds').sort()){const n=f.slice(0,-2),o=`${tmp}/${n}.wasm`;cc(['--target=wasm32','-O3','-Ilib','-Ilib/mini','-Wl,--no-entry,--import-memory,--shared-memory,--max-memory=4294967296,--export-table,--growable-table,--export=__stack_pointer,--gc-sections,--stack-first,-z,stack-size=262144,--strip-all','-ffunction-sections','-o',o,'cmds/'+f,...(HOT.has(n)?[tmp+'/n9end.o']:[]),tmp+'/clib.o',tmp+'/os9lib.o',tmp+'/warm.o']);let w=fs.readFileSync(o);if(HOT.has(n))w=warm(w);add('CMDS/'+n,module_(w,n,{mem:pages(w)}),0x2f);}
// clang は大きいので、disk には「外にある」という印だけのモジュールを置く
const stub=n=>{const e=Buffer.from('clang');return module_(Buffer.concat([Buffer.from([0,97,115,109,1,0,0,0,0,4+e.length,3]),Buffer.from('ext'),e]),n,{mem:0});};for(const n of['clang','wasm-ld','llvm-ar','llvm-nm','llvm-objdump'])add('CMDS/'+n,stub(n),0x2f);
cc(['--target=wasm32','-O3','-c','-o',tmp+'/fast.o','lib/fast.c']);execFileSync('llvm-ar',['rcs',tmp+'/libos9.a',tmp+'/os9lib.o',tmp+'/fast.o',tmp+'/warm.o']);dir('TMP');dir('LIB');dir('LIB/cc');dir('LIB/cc/lib');cc(['--target=wasm32','-O2','-c','-o',tmp+'/n9crt.o','lib/n9crt.c']);add('LIB/cc/lib/n9end.o',fs.readFileSync(tmp+'/n9end.o'),0x0b);add('LIB/cc/lib/n9crt.o',fs.readFileSync(tmp+'/n9crt.o'),0x0b);add('LIB/cc/lib/libos9.a',fs.readFileSync(tmp+'/libos9.a'),0x0b);
for(const f of fs.readdirSync('mods').sort()){const n=f.slice(0,-2),o=`${tmp}/${n}.wasm`;cc(['--target=wasm32-unknown-emscripten','-fPIC','-fvisibility=hidden','-O2','-Ilib','-Ilib/mini','-c','-o',o+'.o','mods/'+f]);execFileSync('wasm-ld',['--experimental-pic','-shared','--import-memory','--shared-memory','--max-memory=4294967296','--no-entry','--strip-debug','-o',o,o+'.o'],{stdio:['ignore','inherit','ignore']});add('CMDS/'+n,module_(fs.readFileSync(o),n,{type:0x21,mem:0}),0x2f);}
for(const f of fs.readdirSync('sys').sort())if(f!=='startup')add('SYS/'+f,fs.readFileSync('sys/'+f),0x0b);
add('startup',fs.readFileSync('sys/startup'),0x0b);
add('DEFS/os9.h',fs.readFileSync('lib/os9.h'),0x0b);for(const f of fs.readdirSync('cmds'))add('SOURCE/'+f,fs.readFileSync('cmds/'+f),0x0b);for(const f of fs.readdirSync('mods'))add('SOURCE/'+f,fs.readFileSync('mods/'+f),0x0b);
for(const f of fs.readdirSync('samples'))add('SAMPLES/'+f,fs.readFileSync('samples/'+f),0x0b);
const head=[],body=[];let at=0;for(const f of files){head.push({n:f.n,a:f.attr,s:f.data?.length??0,o:at});if(f.data){body.push(f.data);at+=f.data.length;}}
const all=Buffer.concat(body),j=Buffer.from(JSON.stringify({ver:crc32(all).toString(16),files:head})),l=Buffer.alloc(8);l.write('N9DK');l.writeUInt32LE(j.length,4);fs.writeFileSync('disk.bin',Buffer.concat([l,j,all]));
fs.rmSync(tmp,{recursive:true});console.log('kernel.wasm',fs.statSync('kernel.wasm').size,' disk.bin',at,'bytes',files.length,'files');
