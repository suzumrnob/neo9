// パソコンとの橋の試験: node test/pc.test.mjs   (Mac / Linux では neo9-pc.py、Windows では PowerShell の windows.txt を動かす)
import {boot,ready,cmd,sleep} from './h.mjs';import {PC} from '../pc.js';import {spawn} from 'node:child_process';import fs from 'node:fs';import os from 'node:os';import path from 'node:path';import net from 'node:net';
const W=process.platform==='win32',D=fs.mkdtempSync(path.join(os.tmpdir(),'n9pc-')),PORT=9100+process.pid%700,CONF=path.join(D,'conf.txt'),OR='https://suzumrnob.github.io',here=n=>path.resolve(import.meta.dirname,'../pc',n);
let ok=0,ng=0;const A=(n,v,x='')=>{if(v)ok++;else{ng++;console.log('NG:',n,x);}};
const NODE=process.execPath,env={...process.env,NEO9_PC_PORT:String(PORT),NEO9_PC_CONF:CONF,NEO9_PC_ORIGIN:'',PATH:path.dirname(NODE)+path.delimiter+process.env.PATH};
const B=W?spawn('powershell.exe',['-NoProfile','-Command',`$OutputEncoding=[Text.Encoding]::UTF8; Get-Content -Raw -Encoding UTF8 '${here('windows.txt')}' | iex`],{env}):spawn('python3',[here('neo9-pc.py')],{env});
let log='';B.stdout.on('data',d=>log+=d);B.stderr.on('data',d=>log+=d);B.on('exit',c=>{if(!B.fin)console.log('橋が終わった',c,log);});
const till=async(f,ms=15000)=>{const t=Date.now();while(Date.now()-t<ms){if(await f())return true;await sleep(20);}return false;};
A('橋が動く',await till(()=>/pc -k (\S+)/.test(log),60000),log);const KEY=/pc -k (\S+)/.exec(log)?.[1];
const ws=(o=OR,h)=>u=>new WebSocket(u,{headers:{origin:o,...h}}),mem={};const pc=new PC({port:PORT,ws:ws(),get:k=>mem[k],set:(k,v)=>mem[k]=v});const m=boot({pc,cols:240,rows:50});await ready(m);
const T=async(c,re,ms=30000)=>{if(process.env.V)console.log('>',c);const r=await cmd(m,c,ms);A(c,typeof re==='string'?r===re:re.test(r),JSON.stringify(r)+' '+log.slice(-300));return r;};
// 頼みごとが来たら、パソコンの側で答える
const ask=async(c,a,re)=>{const n=log.length;m.key(0,c+'\r');A('許可を聞く '+c,await till(()=>/n = [\s\S]*> $/.test(log.slice(n))),log.slice(n)+m.text());const q=log.slice(n);B.stdin.write(a+'\n');await sleep(50);await ready(m);const r=m.text(0,900);A(c+' '+a,re.test(r),r.slice(-400)+log.slice(-300));return q;};
// ----- 守り -----
const raw=h=>new Promise(r=>{const s=net.connect(PORT,'127.0.0.1',()=>s.write(h.join('\r\n')+'\r\n\r\n'));let t='';s.on('data',d=>t+=d);s.on('close',()=>r(t));s.on('error',()=>r(t));setTimeout(()=>s.destroy(),1500);});
const H=(o,host)=>['GET / HTTP/1.1','Host: '+host,'Upgrade: websocket','Connection: Upgrade','Sec-WebSocket-Version: 13','Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==',...(o?['Origin: '+o]:[])];
A('よそのページは断る',/^HTTP\/1.1 403/.test(await raw(H('https://evil.example','127.0.0.1:'+PORT))));A('Origin なしは断る',/ 403/.test(await raw(H('','127.0.0.1:'+PORT))));A('よその名前は断る',/ 403/.test(await raw(H(OR,'evil.example:'+PORT))));A('似た名前は断る',/ 403/.test(await raw(H(OR+'.evil.example','127.0.0.1:'+PORT))));A('公式は受ける',/ 101[\s\S]*s3pPLMBiTxaQ9kYGzzhZRbK\+xOo=/.test(await raw(H(OR,'127.0.0.1:'+PORT))));
await T('pc',/つながっていません[\s\S]*irm https[\s\S]*curl/);await T('pc node -v',/つないだことがありません/);await T('pc -k AAAA-AAAA',/合言葉が違います/);A('違う鍵は覚えない',!mem.pckey);await T(`pc -k ${KEY.toLowerCase()}`,'つながりました');await T('pc',/とつながっています/);
// ----- 許可 -----
await T('pc nosuchprog',/そのプログラムがありません/);
const J=(n,s)=>fs.writeFileSync(path.join(D,n),s);J('up.js',`process.stdin.setEncoding('utf8');let t='';process.stdin.on('data',d=>t+=d).on('end',()=>process.stdout.write(t.toUpperCase()))`);J('raw.js','process.stdin.pipe(process.stdout)');J('args.js','console.log(JSON.stringify(process.argv.slice(2)))');J('big.js',`const b=Buffer.alloc(65536);for(let i=0;i<b.length;i++)b[i]=i*7;let n=0;(function w(){while(n<640){n++;if(!process.stdout.write(b)){process.stdout.once('drain',w);return;}}})()`);J('err.js',`process.stderr.write('E\\n');process.stdout.write('O');process.exitCode=3`);J('hang.js',`require('fs').writeFileSync('pid',''+process.pid);setInterval(()=>{},1000)`);J('sj.js',`process.stdout.write(Buffer.from([0x93,0xfa,0x96,0x7b,10]))`);J('slow.js',`setTimeout(()=>process.stdin.pipe(process.stdout),1500)`);
const d=`-d "${D}"`;
await ask(`pc ${d} node args.js 1`,'n',/断られました/);await ask(`pc ${d} node args.js 1`,'y',/\["1"\]/);const q=await ask(`pc ${d} node args.js 2`,'s',/\["2"\]/);A('本体と場所を見せる',q.includes('args.js 2')&&q.includes(path.basename(D)),q);await T(`pc ${d} node args.js 2`,'["2"]');
await ask(`pc ${d} node args.js 3`,'n',/断られました/);A('記録',/^just\t/m.test(fs.readFileSync(CONF,'utf8'))&&!/^all\t/m.test(fs.readFileSync(CONF,'utf8')));if(!W)A('記録は自分だけが読める',(fs.statSync(CONF).mode&0o77)===0);
m.put('/h0/USER/esc',new TextEncoder().encode(`pc ${d} node args.js "x\x1b[2Jy"\n`));{const k=await ask('/h0/USER/esc','n',/断られました/);A('画面を消す記号は見える形に',!k.includes('\x1b[2J')&&/1b\[2J/.test(k),k);}
await ask(`pc ${d} node args.js 4`,'a',/\["4"\]/);
await T('pc -t node',/文字のプログラム[\s\S]*node/);
// ----- パイプ -----
await T(`pc ${d} node args.js "a b" "" c\\d "e\\\\" 日本語 %PATH% "&" "^|"`,/\["a b","","c\\\\d","e\\\\+","日本語","%PATH%","&","\^\|"\]/);
await T(`echo hello 日本 ! pc ${d} node up.js ! sort`,'HELLO 日本');await T(`echo one ! node.exe ${path.join(D,'up.js')}`,W?'ONE':/ありません/);
{const b=new Uint8Array(3e6);for(let i=0;i<b.length;i++)b[i]=(i*2654435761)>>>13;m.put('/h0/USER/b',b);await cmd(m,`pc ${d} node raw.js </h0/USER/b >/h0/USER/c`,60000);const c=m.get('/h0/USER/c');A('3MB の行き帰り',c&&Buffer.compare(Buffer.from(b),Buffer.from(c))===0,c?.length+' '+m.text().slice(-300));await cmd(m,`pc ${d} node slow.js </h0/USER/b >/h0/USER/c`,60000);A('遅い相手',m.get('/h0/USER/c')?.length===3e6,m.text().slice(-200));}
{const t=performance.now(),r=await cmd(m,`pc ${d} node big.js ! count`,60000);A('40MB',/41943040/.test(r),r);console.log('  パソコン → neo9',(40/(performance.now()-t)*1000).toFixed(0),'MB/s');}
await T(`pc ${d} node err.js >/h0/USER/o`,'E');A('標準出力だけ',new TextDecoder().decode(m.get('/h0/USER/o'))==='O');await T(`pc -j ${d} node sj.js`,'日本');await T(`pc ${d} node big.js ! head`,/ERROR|BLOCK|./);
// 読み手が先にいなくなる、止める、ページが閉じる
const pid=()=>{try{return+fs.readFileSync(path.join(D,'pid'),'utf8');}catch{return 0;}},alive=p=>{try{process.kill(p,0);return true;}catch{return false;}};
m.key(0,`pc ${d} node hang.js\r`);A('始まる',await till(pid));const p1=pid();A('動いている',alive(p1));m.key(0,'\x03');A('Ctrl+C で戻る',await ready(m,0,8000),m.text().slice(-200));A('Ctrl+C でパソコンの側も止まる',await till(()=>!alive(p1)));A('残りのプロセスなし',await till(()=>m.procs().length===1),JSON.stringify(m.procs().map(p=>p.name)));await T('echo ok','ok');
fs.rmSync(path.join(D,'pid'));m.key(0,`pc ${d} node hang.js\r`);await till(pid);const p2=pid();pc.close();A('切れたら戻る',await ready(m,0,8000));A('切れたと言う',/切れました/.test(m.text()));A('切れても勝手に止めない',alive(p2));process.kill(p2);
await T(`echo again ! pc ${d} node up.js`,'AGAIN');A('記録 all',/^all\t/m.test(fs.readFileSync(CONF,'utf8')));
if(W){await ask('pc cmd /c echo 日本語','y',/日本語/);await ask('dir /h0/CMDS ! sort.exe /r','y',/zz|unlink/);await T('pc -t notepad',/窓のアプリ/);await T('pc -t sort',/文字のプログラム/);await ask('echo x ! pc notepad','y',/パイプはつながりません/);await T('pc mklink',/cmd の中の命令/);await T('pc npm',/cmd \/c npm/);await ask('pc powershell -NoProfile -Command "[Console]::Out.WriteLine(\'日本\')"','y',/日本/);await ask('pc ipconfig','y',/IP/);}
else await ask('dir /h0/CMDS ! pc sort -r','y',/unlink/);
{const w=pc.o.ws;pc.close();pc.o.ws=()=>{const f={readyState:0,close(){}};setTimeout(()=>f.onclose?.(),1600);return f;};m.key(0,'pc node -v\r');A('待つ案内',await till(()=>/「許可」を押して/.test(m.text()),1500));await ready(m);A('案内は消える',!/「許可」を押して/.test(m.text())&&/つながりません/.test(m.text()));pc.o.ws=w;}
B.fin=1;m.stop();clearInterval(m.iv);B.kill();if(ng)console.log('--- 橋の窓 ---\n'+log.slice(-3000));console.log(`${ok} 成功, ${ng} 失敗`);process.exit(ng?1:0);
