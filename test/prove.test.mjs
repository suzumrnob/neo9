// テスト部品 testing、prove、公式の形の部品 (import x from "...") の試験: node test/prove.test.mjs
import {boot,ready,cmd} from './h.mjs';import fs from 'node:fs';
let ok=0,ng=0;const net=new Map(),B=s=>Buffer.from(typeof s==='string'?s:JSON.stringify(s)),m=boot({cols:160,rows:200,fetchFile:async u=>{if(net.has(u))return new Uint8Array(net.get(u));if(!u.startsWith('pkg/'))throw new Error(u);return new Uint8Array(fs.readFileSync(new URL('../'+u,import.meta.url)));}});
const A=(n,v,x='')=>{if(v)ok++;else{ng++;console.log('NG:',n,String(x).slice(0,1200));}},T=async(c,re)=>{const r=await cmd(m,c,90000);A(c,typeof re==='string'?r===re:re.test(r),JSON.stringify(r));return r;},P=(n,s)=>m.put('/h0/USER/'+n,B(s)),D=(...l)=>{for(const d of l)m.mkdir('/h0/USER/'+d);};
await ready(m);await cmd(m,'chd /h0/USER');await T('pkg goose',/を入れました/);await T('prove',/^prove: test がありません\n  テストの[^\n]*\n  何も[^\n]*\nERROR #1 [^\n]*$/);
// testing: 書き方は Jest、結果は TAP
const H='import testing;\nfn main() {\n',E='\n}\n';D('test','test/sub');
P('all.goose',H+`describe("a") { test("x") { expect(1 + 1).to_equal(2); }; describe("b") { test("y") { expect("goose").to_equal("goose"); }; }; test("z") { expect(0.1 + 0.2).to_be_close_to(0.3); }; };
test("many") { var v: i64[>..] = [1, 2, 3]; expect(v[..]).to_equal([1, 2, 3]); expect(v[..]).to_contain(2); expect("goose").to_contain("oo"); expect(3).to_be_greater_than(2); expect(2.5).to_be_less_than(3.0); expect(1 < 2).to_equal(true); };
done_testing();`+E);await T('goose all.goose','ok 1 - a x\nok 2 - a b y\nok 3 - a z\nok 4 - many\n1..4');
P('miss.goose',H+`test("p") { expect(1).to_equal(1); };
test("q") {
    expect(13).to_equal(14);
    expect("goose").to_contain("z");
    expect(0.1 + 0.2).to_be_close_to(0.31);
    expect(1).to_be_greater_than(1); expect(1).to_be_less_than(1);
};
test("r") { expect(true).to_equal(false); };
done_testing();`+E);await T('goose miss.goose',/^ok 1 - p\nnot ok 2 - q\n#   Failed at miss\.goose line 5\.\n#          got: 13\n#     expected: 14\n#   Failed at miss\.goose line 6\.\n#          got: goose\n#     expected: containing z\n#   Failed at miss\.goose line 7\.[^]*close to 0\.31\n[^]*> 1\n[^]*< 1\nnot ok 3 - r\n[^]*got: true\n#     expected: false\n1\.\.3\nERROR #2/);
// prove
P('test/a.goose',H+'test("x") { expect(1).to_equal(1); };\ndone_testing();'+E);P('test/helper.goose','fn seven() -> i64 { 7 }\n');P('test/sub/b.goose',H+'test("7") { expect(7).to_equal(7); };\ndone_testing();'+E);
await T('prove',/^test\/a\.goose \.+ ok\ntest\/sub\/b\.goose \.+ ok\nAll tests successful\.\nFiles=2, Tests=2, [\d.]+ wallclock secs\nResult: PASS$/);await T('prove -v test/a.goose',/\nok 1 - x\n1\.\.1\nok\nAll tests/);
P('test/c.goose',H+'test("p") { expect(1).to_equal(1); };\ntest("q") { expect(1).to_equal(2); };\ndone_testing();'+E);P('test/d.goose',H+'test("p") { expect(1).to_equal(1); };'+E);P('test/e.goose',H+'var a: i64[>..] = [1]; var i = 9; test("p") { expect(1).to_equal(1); }; test("r") { expect(a[i]).to_equal(1); };\ndone_testing();'+E);P('test/f.goose','import testing;\nfn main() { zzz(); }\n');
const r=await T('prove',/Files=6, Tests=6, [^\n]*\nResult: FAIL\nERROR #1 [^\n]*$/);A('合わないテスト',/test\/c\.goose \.+ *\nnot ok 2 - q\n#   Failed at c\.goose line 4\.\n[^]*?Failed 1\/2 subtests\n  2 個のうち 1 個が合いませんでした/.test(r),r);A('1..N がない',/test\/d\.goose \(Exit: 0 Tests: 1 Failed: 0\)\n  Parse errors: No plan found/.test(r),r);A('途中で止まる',/index 9 out of bounds[^]*test\/e\.goose \(Exit: 1 /.test(r),r);A('コンパイルできない',/unknown function: zzz[^]*No subtests run/.test(r),r);A('余計な文がない',r.match(/ERROR #/g)?.length===1,r);
P('tap','echo 1..3\necho ok 1\necho ok 2 # SKIP later\necho not ok 3 # TODO soon\n');await T('prove -e shell tap',/tap \.+ ok\n[^]*Tests=3,[^]*PASS$/);P('bail','echo 1..3\necho ok 1\necho "Bail out! no disk"\n');await T('prove -e shell bail',/Bail out!  no disk\n[^]*FAIL/);P('few','echo 1..3\necho ok 1\n');await T('prove -e shell few',/Failed 2\/3 subtests[^]*Bad plan\.  You planned 3 tests but ran 1\./);
P('t.c','#include <stdio.h>\nint main(){puts("1..1\\nok 1 - c");}\n');await cmd(m,'cc t.c -o ctest');await T('prove ./ctest',/ctest \.+ ok\n[^]*PASS$/);await T('prove nai',/nai がありません/);await T('prove -x',/使い方/);await T('dir /h0/TMP',/^(?![^]*prove)/);
// 公式の部品の形: 名前.goose、名前.build、src/、include/、test/
D('mylib','mylib/src','mylib/include','mylib/test');const G={'mylib/mylib.goose':'namespace mylib;\nextern fn ml_add(a: i32, b: i32) -> i32;\n','mylib/mylib.build':'c_sources = ["src/mylib.c"];\nc_include = ["include"];\n','mylib/include/mylib.h':'int ml_add(int, int);\n','mylib/src/mylib.c':'#include "mylib.h"\nint ml_add(int a, int b) { return a + b; }\n','mylib/test/add.goose':'import testing;\nimport mylib from "..";\nfn main() { test("add") { expect(mylib::ml_add(20, 22)).to_equal(42); }; done_testing(); }\n'};for(const n in G)P(n,G[n]);
await T('prove mylib/test',/add\.goose \.+ ok\n[^]*PASS$/);P('u.goose','import mylib from "./mylib";\nfn main() { print(mylib::ml_add(1, 2)); }\n');await T('goose u.goose','3');
P('dyl.c','#include <os9.h>\nEXPORT("add") int add(int a,int b){return a+b;}\n');await cmd(m,'cc -sub dyl.c');D('dylib');P('dylib/dylib.goose','namespace dylib;\nextern "dyl" { fn add(a: i32, b: i32) -> i32; }\n');P('v.goose','import dylib from "./dylib";\nfn main() { print(dylib::add(2, 3)); }\n');await T('goose v.goose','5');
// GitHub から: git の代わりに pkg fetch
const api='https://api.github.com/repos/joe/mylib/',put=(ref,h,add)=>{net.set(api+'commits/'+ref,B({sha:h}));const f=Object.entries(G).map(([n,s])=>[n.slice(6),n.endsWith('.c')?s.replace('a + b',add):s]);net.set(api+`git/trees/${h}?recursive=1`,B({tree:f.map(([path,s])=>({type:'blob',mode:'100644',path,size:s.length}))}));for(const[n,s]of f)net.set(`https://raw.githubusercontent.com/joe/mylib/${h}/${n}`,B(s));};
put('v2','a'.repeat(40),'a + b');P('w.goose','import mylib from "joe/mylib@v2";\nfn main() { print(mylib::ml_add(1, 2)); }\n');await T('goose w.goose',/^(fetching[^\n]*\n)?3$/);A('決まりの場所に入る',m.find('/h0/USER/.goose/pkg/github.com/joe/mylib/v2/mylib.goose')>0);
put('v2','b'.repeat(40),'a * 100 + b');await T('goose w.goose','3');await T('goose fetch --update w.goose',/^(?![^]*error)/);await T('goose w.goose','102');P('x.goose','import nai from "joe/nai@v1";\nfn main() { }\n');await T('goose x.goose',/cannot fetch the package nai from joe\/nai@v1[^]*見つかりません/);await T('goose --offline x.goose',/not fetched/);
// 見本
await T('shell </h0/PKG/goose/samples/mix/make',/^(?![^]*error)/);await T('prove -v /h0/PKG/goose/samples/mix/test',/ok 1 - C mean\nok 2 - C sort_down\nok 3 - BASIC09 grade\nok 4 - Modula-2 Gcd\nok 5 - Modula-2 Largest\n1\.\.5\n[^]*PASS$/);
m.stop();console.log(`${ok} 成功, ${ng} 失敗`);process.exit(ng?1:0);
