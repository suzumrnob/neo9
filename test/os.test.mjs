import fs from'node:fs';
// 実行: node test/os.test.mjs
import {boot,cmd,ready,sleep} from './h.mjs';
let ok=0,ng=0;const m=boot();const T=async(c,want,max)=>{const r=await cmd(m,c,max);const p=want instanceof RegExp?want.test(r):typeof want==='function'?want(r):r===want;if(p)ok++;else{ng++;console.log('NG:',c,'\n  want',String(want),'\n  got ',JSON.stringify(r.slice(0,600)));}return r;};const A=(n,v)=>{if(v)ok++;else{ng++;console.log('NG:',n);}};
A('起動',await ready(m));
await T('echo a b  c','a b c');await T('echo "a b  c"','a b  c');
// 入出力の切り替え
await T('chd /h0/USER','');await T('echo one >f1','');await T('list f1','one');await T('echo two >+f1','');await T('list <f1','one\ntwo');await T('echo three >f1; list f1','three');
await T('list nofile >>err','');await T('list err',/nofile: ERROR #216 - Path Name Not Found/);
await T('list nofile',/^nofile: ERROR #216 - Path Name Not Found\n  その名前のファイルやディレクトリはありません\n  つづりと[^\n]*$/);await T('del nofile',/ERROR #216[^\n]*\n  その名前の/);{const F=fs.readFileSync('sys/errmsg','utf8'),t=[...fs.readFileSync('lib/os9lib.c','utf8').matchAll(/\{(\d+),"([^"]+)"\}/g)].map(x=>x[1]+' '+x[2]);A('番号の説明がそろっている',t.length>20&&t.every(x=>new RegExp('^'+x+'\\n  \\S','m').test(F)));A('説明が画面の幅に入る',F.split('\n').every(l=>[...l].reduce((n,c)=>n+(c.codePointAt(0)>255?2:1),0)<=68));A('説明の大きさ',Buffer.byteLength(F)<8000&&!F.includes('\r'));};await T('nocmd',/nocmd: ERROR #221 - Module Not Found\n  その名前の命令やプログラムはありません/);
// パイプ
await T('echo b a >x; echo c >+x; sort x ! count',/2 lines +3 words +6 bytes/);await T('dir /h0/CMDS ! grep "d" ! sort -r ! count',/\d+ lines/);await T('list /h0/SOURCE/shell.c ! list ! list ! list ! count',/lines/);
await T('echo x ! tee t1 t2 ! list; list t1 t2','x\nx\nx');
// まとめて・続けて・裏で
await T('(echo 1; echo 2) >g; count g',/2 lines/);await T('(echo 1; echo 2) ! count',/2 lines/);await T('echo 1 ; echo 2;echo 3','1\n2\n3');
await T('sleep 0.3 &',/^\[\d+\]$/);await T('sleep 0.6; echo done',/^\[\d+\] done\ndone$/);await T('w','');await T('procs',r=>r.split('\n').length===3);
await T('sleep 5 & kill 99',/ERROR #224/);{const r=await cmd(m,'procs');const p=/^ *(\d+).*sleep$/m.exec(r)?.[1];A('sleep が見える',p);await T('kill '+p,'');await sleep(100);await T('procs',r=>!/ sleep$/m.test(r));}
// 手続きファイル
await T('echo "echo hello $1 $2" >s1; s1 A B','hello A B');await T('(echo "echo 1"; echo "list zzz"; echo "echo 2") >s2; s2',r=>/^1\nzzz: ERROR/.test(r)&&!/\n2/.test(r));
// 名前の広がり
await T('echo t?','t1 t2');await T('echo /h0/S*','/h0/SAMPLES /h0/SOURCE /h0/startup /h0/SYS');await T('echo "t?"','t?');await T('del t1 t2; echo t*','t*');
// ファイル
await T('makdir d1; makdir d1/d2; echo in >d1/d2/f; chd d1/d2; pd','/h0/USER/d1/d2');await T('list ../../d1/d2/f','in');await T('list .../d1/d2/f','in');await T('chd ../..; pd','/h0/USER');
await T('del d1',/ERROR #214/);await T('rename d1/d2 d3; list d3/f; dir d1','in');await T('chd d3; chd ..; pd','/h0/USER');await T('rename d3 d3/x',/ERROR #214/);await T('rename f1 F1x; list f1X','three');await T('copy F1x d3; list d3/f1x','three');await T('copy F1x F1x',/218/);await T('deldir -y d3',/3 deleted/);await T('deldir -y d1',/1 deleted/);
await T('echo 日本語の中身 >漢字.txt; list 漢字.txt','日本語の中身');await T('dir',/漢字\.txt/);await T('attr F1x -w','----r--r  F1x');await T('echo z >F1x',/ERROR #214/);await T('attr F1x w','----r-wr  F1x');
await T('copy /h0/CMDS/shell big; copy big big2; merge big big2 big big2 >big4; count big4',/bytes/);await T('cmp1',/221/);
{const a=m.get('/h0/CMDS/shell'),b=m.get('/h0/USER/big4');A('つないだ中身',b.length===a.length*4&&a.every((v,i)=>v===b[i]&&v===b[i+a.length*3]));}
await T('dir -e >/nil','');await T('echo hi >/term','hi');await T('free',/Free +: \d+ blocks/);
// モジュール
await T('load echo; mdir',/echo/);await T('mdir -e',/Prog +1 +1 .* echo/);await T('unlink echo; mdir',r=>!/echo/.test(r));await T('ident -x dir',/Good\)[\s\S]*Program/);await T('ident -m shell',/Module name : shell[\s\S]*Good/);await T('ident F1x',/ERROR #205/);
await T('copy /h0/CMDS/echo e2; dump -m shell 0 16',/^00000000  00 61 73 6D/);await T('merge /h0/CMDS/echo /h0/CMDS/date >two; load two; mdir',r=>/echo/.test(r)&&/date/.test(r));await T('unlink echo date','');
await T('plot fsin',/y = sin\(x\)[\s\S]*[⠁-⣿]/);await T('plot fbell -3 3',/exp/);await T('plot echo',/ERROR #/);await T('mdir',r=>!/fsin/.test(r));
// ダンプ
await T('echo ABCDEFGHIJKLMNOPQ >q; dump q','00000000  41 42 43 44 45 46 47 48  49 4A 4B 4C 4D 4E 4F 50  ABCDEFGHIJKLMNOP\n00000010  51 0A                                             Q.');await T('dump -p 1 0 32',/^00000000 /);await T('dump -s 0 32',/^00000000 /);await T('dump -p 50',/ERROR #224/);
// 止める
m.key(0,'sleep 100\r');await sleep(200);m.key(0,'\x03');A('Ctrl+C で sleep',await ready(m,0,2000));
m.key(0,'spin\r');await sleep(300);m.key(0,'\x03');A('Ctrl+C で spin',await ready(m,0,3000));await T('procs',r=>!/spin/.test(r));
m.key(0,'spin ! list\r');await sleep(300);m.key(0,'\x03');A('Ctrl+C でパイプ',await ready(m,0,3000));await T('spin &',/\[/);{const p=/^ *(\d+).*spin$/m.exec(await cmd(m,'procs'))?.[1];await T('kill '+p,'');await sleep(500);await T('procs',r=>!/spin/.test(r));}
m.key(0,'(sleep 100; echo NO)\r');await sleep(200);m.key(0,'\x03');A('Ctrl+C でまとめ',await ready(m,0,2000));await T('procs',r=>r.split('\n').length===3);m.key(0,'\x03');await T('echo ok','ok');
// 行の編集と補完
await T('echo abd\x1b[Dc','abcd');await T('echo xあい\x1b[D\x7fう','xうい');m.key(0,'junk\x18');await T('echo k','k');m.key(0,'\x1b[A');await sleep(30);m.key(0,'\r');await sleep(50);A('前の行',/k\nneo9/.test(m.text()));await T('ech\tq','q');await T('list /h0/USER/F1\t','three');
await T('echo '+'x'.repeat(100)+'\x1b[H\x1b[F'+'\x7f'.repeat(98),/xx$/);
// && と ||
for(const[c,w]of[['echo a && echo b','a\nb'],['echo a || echo b','a'],['del zz || echo no',/#216[\s\S]*\nno$/],['del zz && echo no',r=>/#216/.test(r)&&!/\nno$/.test(r)],['del zz && echo x || echo y',/\ny$/],['echo a || echo x && echo y','a\ny'],['echo a || (echo x; echo z) ; echo c','a\nc'],['(echo a && del zz) || echo d',/^a\n[\s\S]*\nd$/],['echo a&&echo b||echo c','a\nb'],['echo "a && b"','a && b'],['echo x ! grep x && echo y','x\ny'],['nocmd ! list && echo z || echo w',/^nocmd: [^\n]*221[\s\S]*\nw$/],['shell -c "del zz || echo k" && echo m',/\nk\nm$/]])await T(c,w);
await T('(echo "del zz || echo e1"; echo "del zz && echo e2"; echo "echo e3"; echo "del zz"; echo "echo e4") >sa; sa',r=>/e1/.test(r)&&!/^e2/m.test(r)&&/^e3/m.test(r)&&!/^e4/m.test(r));
m.key(0,'sleep 100 || echo NO\r');await sleep(200);m.key(0,'\x03');await ready(m,0,2000);A('Ctrl+C なら || へ進まない',!/^NO$/m.test(m.text()));
// alias
await T("alias ll='echo L' q=pd",'');await T('ll a b','L a b');await T('q',"/h0/USER");await T('alias',"alias ll='echo L'\nalias q='pd'");await T('alias ll',"alias ll='echo L'");await T("alias lm='ll x; q'; lm",'L x\n/h0/USER');await T('(lm; lm) ! count',/4 lines/);await T('echo ll','ll');await T('"ll"',/221/);await T("alias two='echo 1 && echo 2'; two",'1\n2');await T('unalias ll; ll',/221/);await T('unalias ll',/ll はありません/);await T("alias a/b=c",/使えません/);await T("alias z='x",/閉じる ' がありません/);await T('alias nn',/まだありません/);await T("alias e='echo' ; e k ! e2x || e w",/w$/);
// 履歴
await T('history 1',/^ +\d+  history 1$/);await T(' echo himitsu','himitsu');await T('history 2',r=>!/himitsu/.test(r)&&/history 1\n/.test(r));await T('history x',/使い方/);
{const K=async(s,n=60)=>{m.key(0,s);await sleep(n);};const row=()=>{const x=m.term(0);return m.line(0,x.y,x);};await T('echo kouho one','kouho one');await K('echo kou');A('候補が見える',/echo kouho one$/.test(row()));const x=m.term(0).x;await K('X');A('違えば消える',/echo kouX$/.test(row()));await K('\x7f');A('戻すとまた出る',/kouho one$/.test(row())&&m.term(0).x===x);await K('\r');A('Enter では候補は入らない',/^kou$/m.test(m.text()));await ready(m);await K('echo kouho');await K('\x1b[C');await K('!');A('→ で決まる',/echo kouho one!$/.test(row()));await K('\x18');
await K('\x12');await K('KOUHO');A('Ctrl+R で見つける',/探す: KOUHO  echo kouho one$/.test(row()));await K('\x1b[C');A('→ なら直せる',/\$ echo kouho one$/.test(row()));await K('\x18');await K('\x12');await K('zzzz');A('ないとき',/見つかりません/.test(row()));await K('\x07');A('やめる',/\$$/.test(row()));await K('\x12');await K('echo');const r1=row();await K('\x12');A('もう一度で前へ',row()!==r1);await K('\x07');await K('\x12');await K('kouho o');await K('\r');await ready(m);A('Enter で動く',m.text().split('\n').slice(-2)[0]==='kouho one');await K('\x12');await K('\x03');A('Ctrl+C でやめる',await ready(m,0,1000));
// 端末を開き直しても残る。長い候補は行からはみ出さない
m.start(1);await ready(m,1);m.key(1,'echo kouho');await sleep(80);{const y=m.term(1);A('別の端末でも',/echo kouho one$/.test(m.line(1,y.y,y)));}m.key(1,'\x18exit\r');await T('echo '+'w'.repeat(200),/w$/);const y0=m.term(0).y;await K('echo www');A('はみ出さない',m.term(0).y===y0&&row().length<80);await K('\x18');}
{const g=m.get('/h0/startup');m.put('/h0/startup',new TextEncoder().encode("alias su='echo from startup'\n"));m.start(2);await ready(m,2);m.key(2,'su\r');await sleep(200);A('startup の alias',/\nfrom startup\n/.test(m.text(2)));m.key(2,'exit\r');m.put('/h0/startup',g);}
await T('history -c; history',/消しました\nまだありません/);
// watch
{const K=async(s,n)=>{m.key(0,s);await sleep(n);},n=()=>(m.text(0,900).match(/^W1$/gm)||[]).length;await T('makdir wd; chd wd; watch echo a',/見張るソースがありません/);m.put('/h0/USER/wd/a.rb',new Uint8Array([49]));m.put('/h0/USER/wd/b.txt',new Uint8Array([49]));await K('watch echo W1\r',700);A('初めに動く',n()===1&&/成功。保存を待って/.test(m.text()));m.put('/h0/USER/wd/b.txt',new Uint8Array([50]));await sleep(500);A('ほかの種類では動かない',n()===1);m.put('/h0/USER/wd/a.rb',new Uint8Array([50]));await sleep(800);A('保存で動く',n()===2&&/a\.rb が変わりました/.test(m.text()));await K('\x03',300);A('watch を終える',await ready(m,0,2000));
await K('watch -w b.txt "del zz"\r',700);A('失敗を知らせる',/失敗 \(216\)/.test(m.text()));await K('\x03',100);await ready(m,0,2000);await K('watch -w b.txt "sleep 50; echo NO"\r',500);m.put('/h0/USER/wd/b.txt',new Uint8Array([51,51]));await sleep(900);await K('\x03',100);A('動いている途中でも終える',await ready(m,0,3000));await T('procs',r=>(r.match(/sleep$/gm)||[]).length===0&&!/watch/.test(r));await K('watch -n 0.2 echo W2\r',900);A('決まった間ごと',/秒ごと: echo W2/.test(m.text()));await K('\x03',200);await ready(m,0,2000);await K('watch -w b.txt echo a && echo NEXT\r',500);await K('\x03',100);await ready(m,0,2000);A('Ctrl+C で && へ進まない',!/^NEXT$/m.test(m.text(0,900)));await T('watch -n 0 pd',/0\.1 以上/);await T('watch -q pd',/-q は使えません/);await T('watch -w none pd',/216/);await T('chd ..; deldir -y wd',/deleted/);}
// build
m.key(0,'build bb\r');await sleep(60);m.key(0,'line1\rline2\r\r');await T('list bb','line1\nline2');
// 端末を増やす
// 日付で動く命令、間をあけて動く命令
for(const[c,w]of[['atdate -d 12/25 12/25 echo yes','yes'],['atdate -d 12/24 12/25 echo yes',''],['atdate -d 1/2 12/28-1/3 echo yes','yes'],['atdate -d 12/27 12/28-1/3 echo yes',''],['atdate -d 2026/12/26 sat,sun echo yes','yes'],['atdate -d 2026/12/25 土,日 echo yes',''],['atdate -d 2026/12/28 fri-mon echo yes','yes'],['atdate -d 5/1 */1 echo yes','yes'],['atdate -d 5/2 */1 echo yes',''],['atdate -d 12/9 12/* echo yes','yes'],['atdate -not -d 12/9 12/25 echo yes','yes'],['atdate -d 2026/12/25 2025/12/25 echo yes',''],['atdate -d 12/25 12/25 "echo a; echo b"','a\nb'],['atdate -d 12/25 12/25 echo "x  y;z"','x  y;z'],['every echo hi','hi'],['every day echo d','d'],['every day echo d',''],['every week echo d','d'],['every 3 echo t','t'],['every 3 echo t',''],['every 3 echo t',''],['every 3 echo t','t']])await T(c,w);
await T('atdate 13/1 echo',/月は 1 から 12 です/);await T('atdate 2/30 echo',/その日はありません/);await T('atdate 12/25',/動かす命令を書いてください/);await T('every day',/動かす命令を書いてください/);await T('fly zzz',/zzz という絵はありません/);await T('fly santa','');await T('fly -next geese snow; list /h0/SYS/fly.last','geese');await T('fly -next geese snow; list /h0/SYS/fly.last','snow');await T('fly -next geese snow; list /h0/SYS/fly.last','geese');
// startup は起動して初めの 1 回だけ。書き変えたものは、新しい版でも残る
{const put=s=>m.put('/h0/startup',new TextEncoder().encode(s)),get=()=>new TextDecoder().decode(m.get('/h0/startup'));put('echo BOOT\n');m.install();A('startup を上書きしない',get()==='echo BOOT\n');m.booted=false;m.resize(3,60,20);m.start(3);await ready(m,3);A('startup が動く',/BOOT/.test(m.text(3)),m.text(3));m.key(3,'exit\r');await sleep(300);const n=m.text(3).split('BOOT').length;m.start(3);await ready(m,3);A('足した端末では動かない',m.text(3).split('BOOT').length===n,m.text(3));m.key(3,'exit\r');
put('* /h0/startup : neo9 が起動したときに実行される手続きファイル\n* 行の始めが * ならメモ。好きな命令を書き足せます\n');m.install();A('前の版の初めの startup は新しくする',/atdate 12\/25 fly santa/.test(get()),get());
m.start(3);await ready(m,3);m.key(3,'ver -x\r');await sleep(300);A('初めの startup で ver が使える',/9ver -a/.test(m.text(3)),m.text(3));m.key(3,'exit\r');await sleep(100);}
m.resize(1,60,20);m.start(1);A('2 つ目の端末',await ready(m,1));m.key(1,'echo second\r');await sleep(100);A('2 つ目の表示',/second/.test(m.text(1)));await T('echo to1 >/w1','');A('別の端末へ',/to1/.test(m.text(1)));
// たくさん
m.put('/h0/SYS/release',new TextEncoder().encode('2026-12-30 0123456789\n'));await T('9ver','neo9 level 2  版 2026-12-30 (012345)');await T('9ver -a',/^neo9 level 2  版 2026-12-30 \(012345\)/);await T('9ver -x',/9ver -a/);await T('del /h0/SYS/release; 9ver',/ページを読み直す/);await T('help 9ver',/9ver -a/);
await T('mandel -p 8',/8 processes/,30000);await T('help dir',/dir/);
{const N=60;for(let i=0;i<N;i++)await cmd(m,'echo '+i+' ! list ! list');A('くり返し',m.info().workers<20);}
await T('sleep 1 & sleep 1 & sleep 1 & sleep 1 & sleep 1 & sleep 1 & sleep 1 & sleep 1 & sleep 1 & echo many',/many/);await T('w; procs',r=>!/sleep$/m.test(r));
// 保存と復元
{const inf=m.info();await cmd(m,'del big big2 big4 two e2');A('空きが戻る',m.info().free>inf.free);const n=m.info().blocks;const end=m.disk0+4096*4096;const img=m.u8.slice(m.disk0,end);const m2=boot();await ready(m2);m2.restore(img);m2.mount();A('復元',new TextDecoder().decode(m2.get('/h0/USER/漢字.txt'))==='日本語の中身\n'&&m2.info().blocks===n);
// 空き表とファイルの照らし合わせ
const used=new Set([0]);const I=m.i32,D=m.disk0>>2,map=I[D+5-0+0];const id={map:I[D+5],mapn:I[D+6]};for(let i=0;i<id.mapn;i++)used.add(id.map+i);let dup=0;const seen=new Set();const walk=f=>{if(seen.has(f))return;seen.add(f);if(used.has(f))dup++;used.add(f);const p=m.K.m_fdp(f)>>>0;for(let i=0;i<m.i32[p+8>>2];i++)for(let k=0;k<m.i32[p+68+i*8>>2];k++){const b=m.i32[p+64+i*8>>2]+k;if(used.has(b))dup++;used.add(b);}if(m.stat(f).dir)for(const e of m.list(f))walk(e.fd);};walk(m.find('/h0'));const bm=m.disk0+id.map*4096;let cnt=0,miss=0;for(let b=0;b<n;b++){const u=m.u8[bm+(b>>3)]>>(b&7)&1;cnt+=u;if(!!u!==used.has(b))miss++;}A(`空き表 重なり${dup} くい違い${miss}`,!dup&&!miss);A('空きの数',n-cnt===m.info().free);m2.stop();}
console.log(`${ok} 成功, ${ng} 失敗`);m.stop();process.exit(ng?1:0);
