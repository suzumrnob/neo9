// Goose (https://github.com/aardappel/goose)。コンパイラー本体は、機械の側で組み立てておく:  tools/goose.sh ../ext  (goose/README.md)
import {execFileSync} from 'node:child_process';
export default async(k,fs,path)=>{const S=k.src('goose/src/'),G=path.resolve('goose')+'/',E={encoding:'utf8'};const walk=(d,p='')=>fs.readdirSync(d+p,{withFileTypes:true}).flatMap(f=>f.isDirectory()?walk(d,p+f.name+'/'):[p+f.name]);
k.file('bin/goose.wasm',k.src('goose/goose.wasm'));for(const f of fs.readdirSync(S+'stdlib'))k.file('stdlib/'+f,S+'stdlib/'+f);k.file('stdlib/neo9.goose',G+'rt/neo9.goose');for(const f of['neo9_rt.h','dlfcn.h','sys/mman.h','n9gfx.c'])k.file('rt/'+f,G+'rt/'+f);
k.put('n9gfx.c',G+'rt/n9gfx.c');await k.run('cc -O2 -c n9gfx.c');k.file('rt/n9gfx.o',k.get('n9gfx.o'));
for(const f of fs.readdirSync(G+'samples'))k.file('samples/'+f,G+'samples/'+f);
// 公式の見本。スレッドと、公式の gfx を使うものは、まだ動かないので入れない
for(const f of fs.readdirSync(S+'samples'))if(/\.goose$|^call_c\.h$/.test(f)&&!/^(23|27|28|29|30|31|32)_/.test(f))k.file('samples/official/'+f,S+'samples/'+f);for(const f of['alice.txt','calc.stdin','sample.json'])k.file('samples/official/data/'+f,S+'samples/data/'+f);
k.file('LICENSE',S+'LICENSE');k.file('LICENSES/cute_spirv.txt',Buffer.from(fs.readFileSync(S+'third_party/cute_spirv/README.md','utf8')+'\n'+fs.readFileSync(S+'third_party/cute_spirv/cute_spirv.h','utf8').split('\n').slice(0,60).join('\n')+'\n'+fs.readFileSync(S+'third_party/cute_spirv/cute_spirv.h','utf8').split('\n').slice(-60).join('\n')));k.file('LICENSES/llvm.txt',path.resolve('LICENSES/llvm-LICENSE.txt'));k.file('README.md',G+'README.md');
const[h,d]=execFileSync('git',['-C',S,'log','-1','--format=%h %cd','--date=format:%Y.%m.%d'],E).trim().split(' ');
return{version:d,title:'Goose (速さとメモリーの安全を両立する新しい言語)',license:'Apache-2.0',home:'https://github.com/aardappel/goose',author:'Wouter van Oortmerssen ほか',needs:['cc'],bin:{goose:'bin/goose.wasm'},about:['ヒープもごみ集めもないのに、メモリーの間違いが起きない言語です。C に直して LLVM でコンパイルします。',`公開されている本物のコンパイラー (${h}) を、neo9 の中で動くようにしました。`],
usage:['goose /h0/PKG/goose/samples/hello.goose','goose /h0/PKG/goose/samples/swarm.goose    (窓に 5 万個の粒)','公式の見本: /h0/PKG/goose/samples/official   説明: help goose']};};
