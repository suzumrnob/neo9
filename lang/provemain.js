// prove: TAP (Test Anything Protocol) を書くテストをまとめて動かし、合計を出す。使い方と表示は Perl の prove にならう。書き方は help prove
const out=s=>os.print(s+'\n'),usage=()=>{os.eprint('使い方: prove [-v] [-e 命令] [ファイルかディレクトリー ...]\n  くわしくは help prove\n');os.exit(1);};
let verbose=false,exec='';const args=[];for(let i=0;i<os.args.length;i++){const a=os.args[i];if(a==='-v'||a==='--verbose')verbose=true;else if(a==='-e'||a==='--exec'){exec=os.args[++i];if(!exec)usage();}else if(a==='-r')continue;else if(a[0]==='-')usage();else args.push(a);}
// ディレクトリーからは、main のある .goose (公式の Goose の決まりで、test/ の 1 ファイルが 1 つのプログラム) と、testing を読む .rb を拾う
const rb=/^\s*require\s*\(?\s*['"]testing['"]/m;
const isdir=f=>os.list(f)!==null,walk=d=>(os.list(d)||[]).sort((a,b)=>a.name<b.name?-1:1).flatMap(f=>{const n=d+'/'+f.name;return f.dir?walk(n):/\.goose$/.test(n)&&/^\s*fn\s+(::)?main\b/m.test(os.text(n)||'')||/\.rb$/.test(n)&&rb.test(os.text(n)||'')?[n]:[];});
if(!args.length)args.push(['test','t','spec'].find(isdir)||'test');const files=[];for(const a of args){const n=a.replace(/(.)\/+$/,'$1');if(isdir(n))files.push(...walk(n));else if(os.exists(n))files.push(n);else{os.eprint(`prove: ${n} がありません\n  テストのファイルかディレクトリーの名前を確かめてください\n  何も書かなければ、今いる場所の test を探します\n`);os.exit(1);}}
if(!files.length){out('Files=0, Tests=0');out('  テストがありません\n  main のある .goose か、require "testing" のある .rb を test に置いてください\n  help prove に見本があります');out('Result: NOTESTS');os.exit(0);}
if(!exec&&files.some(f=>/\.rb$/.test(f))&&!os.exists('/h0/CMDS/mruby')){os.eprint('prove: .rb のテストを動かす mruby が入っていません\n  pkg mruby  で入ります\n');os.exit(1);}
// 終了コードの意味
const EXIT=(st,r)=>st===r.bad.length?`合わないテストの数、${st} を返しました`:os.err(st).split('\n')[1]?.trim()||(r.plan<0?'コンパイルできないか、途中で止まりました。上の表示を見てください':'テストは終わりましたが、プログラムが 0 以外を返しました');
// TAP を読む
const parse=t=>{const r={plan:-1,ran:0,ok:0,bad:[],skip:0,todo:0,note:[],bail:'',seen:new Set(),err:[]};let show=false;for(const l of t.split(/\r?\n/)){let m;
if(m=/^(not )?ok\b(?:\s+(\d+))?\s*(.*)$/.exec(l)){const n=m[2]?+m[2]:r.ran+1,d=/(?:^|[^\\])#\s*(SKIP|TODO)\b/i.exec(m[3])?.[1].toUpperCase();r.ran++;if(r.seen.has(n))r.err.push(`Tests out of sequence.  Found (${n}) but expected (${r.ran})\n    テストの番号が順番どおりではありません`);r.seen.add(n);if(d==='SKIP')r.skip++;if(d==='TODO')r.todo++;show=!!m[1]&&!d;if(show){r.bad.push(n);r.note.push(l);}else r.ok++;}
else if(m=/^1\.\.(\d+)/.exec(l)){if(r.plan>=0)r.err.push('More than one plan found in TAP output\n    テストの数の行 1..N が 2 つ以上あります\n    done_testing は最後に 1 回だけ呼びます');r.plan=+m[1];show=false;}else if(m=/^Bail out!\s*(.*)/.exec(l)){r.bail=m[1]||'no reason';break;}else if(show&&/^(#|\s)/.test(l))r.note.push(l);}
if(r.plan<0)r.err.push('No plan found in TAP output\n    テストの数の行 1..N がありません\n    最後まで動いたか、終わりに done_testing(); があるか見てください');else if(r.plan!==r.ran)r.err.push(`Bad plan.  You planned ${r.plan} tests but ran ${r.ran}.\n    ${r.plan} 個の予定で、動いたのは ${r.ran} 個です`);return r;};
const q=s=>'"'+s+'"',wide=Math.max(...files.map(f=>f.length))+1,tmp=`/h0/TMP/prove.${os.id}`,t0=os.tick(),sum=[];let tests=0,failed=0,stop='';
for(const f of files){const g=/\.goose$/.test(f),run=exec?`${exec} ${q(f)}`:g?`goose ${q(f)}`:/\.rb$/.test(f)?`mruby ${q(f)}`:q(f),dots='.'.repeat(Math.max(2,wide-f.length+2));os.print(`${f} ${dots} `);if(verbose)out('');
const st=os.fork('shell',['-c',run],{1:tmp,2:tmp+'e'})&255,text=os.text(tmp)||'',er=(os.text(tmp+'e')||'').replace(/(^|\n)ERROR #\d+[^\n]*\n(  [^\n]*\n)*$/,'$1');os.del(tmp);os.del(tmp+'e');const r=parse(text);tests+=r.ran;
if(verbose){os.print(text);os.print(er);}
if(r.plan<0&&(st===2||st===3)){out('');stop='Interrupted';break;}
if(r.bail){out('');stop='Bail out!  '+r.bail;sum.push([f,st,r]);break;}
// 合わないテストの数を終了コードにするのは決まりのうちなので、それ以外のときだけ知らせる
const wrong=r.bad.length||r.err.length||st;if(!wrong){out(r.plan===0?'skipped':'ok');continue;}
failed++;sum.push([f,st,r]);out('');if(!verbose){for(const l of r.note)out(l);if(r.plan<0||st&&!r.bad.length)os.print(er);}if(st)out(`Dubious, test returned ${st}\n  ${EXIT(st,r)}`);const n=r.plan>0?r.plan:r.ran,miss=r.bad.length+Math.max(0,n-r.ran);out(!n?'No subtests run\n  テストが 1 つも動きませんでした':miss?`Failed ${miss}/${n} subtests\n  ${n} 個のうち ${miss} 個が合いませんでした`:`All ${n} subtests passed\n  テストは ${n} 個とも合っていますが、終わり方に問題があります`);}
if(!sum.length&&!stop)out('All tests successful.');else if(sum.length){out('\nTest Summary Report\n-------------------');for(const[f,st,r]of sum){out(`${f} (Exit: ${st} Tests: ${r.ran} Failed: ${r.bad.length})`);if(r.bad.length)out(`  Failed test${r.bad.length>1?'s':''}:  ${r.bad.join(', ')}`);if(st)out(`  Non-zero exit status: ${st}`);for(const e of new Set(r.err))out(`  Parse errors: ${e}`);}}
if(stop)out(stop);out(`Files=${files.length}, Tests=${tests}, ${Math.max(0,(os.tick()-t0)/1000).toFixed(1)} wallclock secs`);out(`Result: ${sum.length||stop?'FAIL':'PASS'}`);os.exit(sum.length||stop?1:0);