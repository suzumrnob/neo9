// 9ver: 動いている neo9 の版。-a なら、ブラウザーと、入れてあるパッケージの版も。新しい版があれば、まとめて新しくするかを尋ねる
// 版は、起動のときに main.js が /h0/SYS/release に書いたもの (ページの上に出るものと同じ)
const out=s=>os.print(s+'\n'),fail=s=>{os.eprint('9ver: '+s+'\n');os.exit(1);},js=n=>{try{return JSON.parse(os.text(n)||'null');}catch{return null;}};
const a=os.args[0];if(os.args.length>1||a!==undefined&&a!=='-a')fail(`${os.args.join(' ')} は使えません\n  9ver       neo9 の版\n  9ver -a    パッケージの版も出し、新しい版があれば、まとめて新しくできます`);
const r=/^(\S+) (\w+)/.exec(os.text('/h0/SYS/release')||'');
out('neo9 level 2  '+(r?`版 ${r[1]} (${r[2].slice(0,6)})`:'版がわかりません\n  ページを読み直すと、出るようになります'));
const first=(l,u)=>l.find(x=>x[1].test(u)),R='/h0/PKG',have=n=>js(`${R}/${n}/neo9.json`);
// 1.10 は 1.9 より新しい
const newer=(x,y)=>{const p=String(x).split(/\D+/),q=String(y).split(/\D+/);for(let i=0;i<Math.max(p.length,q.length);i++){const d=(+p[i]||0)-(+q[i]||0);if(d)return d>0;}return false;};
if(a){const u=globalThis.navigator?.userAgent||'',b=first([['Edge',/Edg\/(\d+)/],['Firefox',/Firefox\/(\d+)/],['Chrome',/Chrome\/(\d+)/],['Safari',/Version\/(\d+).*Safari/]],u),s=first([['Android',/Android/],['iOS',/iPhone|iPad/],['Windows',/Windows/],['ChromeOS',/CrOS/],['Mac',/Mac OS/],['Linux',/Linux/]],u);
if(b)out(`ブラウザー  ${b[0]} ${b[1].exec(u)[1]}${s?` (${s[0]})`:''}`);
const l=(os.list(R)||[]).filter(f=>f.dir).map(f=>[f.name,have(f.name)]).filter(x=>x[1]?.version).sort((x,y)=>x[0]<y[0]?-1:1);
if(!l.length)out('パッケージは、まだ入っていません (pkg list で一覧)');
else{const T=`${R}/.9ver.${os.id}`,got=os.net({op:'get',url:'pkg/index.json',path:T,quiet:1}),C=got<0?null:js(T);os.del(T);
// 公式の一覧と同じもの (一覧、同じ GitHub、同じ題のファイルから入れたもの) だけを比べる。同じ名前でも、ほかの人のところから入れたものには触らない
const old=[],w=Math.max(...l.map(x=>x[0].length))+2,z=Math.max(...l.map(x=>String(x[1].version).length))+2;out('入っているパッケージ');
for(const[n,m]of l){const p=C?.packages?.find(p=>p.name===n),f=js(`${R}/${n}/.files`)?.from||'',same=p&&(f==='neo9'||m.title===p.title||!!p.home&&p.home.endsWith('/'+f.split('@')[0])),up=same&&newer(p.version,m.version);if(up)old.push([n,p.version]);out(('  '+n.padEnd(w)+String(m.version).padEnd(up?z:0)+(up?`-> ${p.version} が出ています`:'')).trimEnd());}
if(!C)out('新しい版があるかは、わかりませんでした\n  ネットワークにつながっているかを確かめて、もう一度 9ver -a と打ってください');
else if(!old.length)out('どれも新しい版です');
else{os.print(`${old.length} 個を、全部アップデートしますか? (y/n) `);const t=os.line();if(typeof t!=='string'||!/^\s*y/i.test(t))out('そのままにしました');
else{const ng=[];for(const[n,v]of old){const e=os.fork('pkg',['install','-y',n]);if(e&255||have(n)?.version!==v)ng.push(n);}
if(ng.length)fail(`新しくできませんでした: ${ng.join(' ')}\n  ネットワークとディスクの空き (free) を確かめて、もう一度 9ver -a と打ってください`);out('全部新しくなりました。開いているアプリは、閉じて開き直すと新しくなります');}}}}
