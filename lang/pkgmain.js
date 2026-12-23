// pkg: パッケージ (プログラム、ライブラリー、データ) を取り寄せて入れる。書き方は help pkg、作り方は README
const R='/h0/PKG',IDX=R+'/.index.json',say=s=>os.print(s+'\n'),bad=s=>{os.eprint('pkg: '+s+'\n');os.exit(0x101);};
const js=(n,quiet)=>{const t=os.text(n);if(t===null)return null;try{return JSON.parse(t);}catch(e){if(quiet)return null;bad(`${n}: neo9.json の書き方の誤り: ${e.message}`);}};
const NAME=/^[a-z0-9][a-z0-9_-]{0,27}$/,okpath=p=>typeof p==='string'&&p.length<200&&p.split('/').every(x=>x&&x!=='.'&&x!=='..'&&x.length<55&&!/[\x00-\x1f"]/.test(x));
const size=n=>n>=1048576?(n/1048576).toFixed(1)+' MB':Math.max(1,Math.round(n/1024))+' KB',width=s=>[...s].reduce((a,c)=>a+(c.codePointAt(0)>=0x1100?2:1),0),pad=(s,n)=>s+' '.repeat(Math.max(1,n-width(s)));
const mkdirs=p=>{const s=p.split('/');for(let i=3;i<=s.length;i++)os.mkdir(s.slice(0,i).join('/'));},up=p=>p.slice(0,p.lastIndexOf('/'));
const have=n=>js(`${R}/${n}/neo9.json`,true),recs=n=>js(`${R}/${n}/.files`,true)||{files:[],out:[]},installed=()=>(os.list(R)||[]).filter(f=>f.dir).map(f=>f.name).filter(have);
const yes=(q,o)=>{if(o.y)return true;os.print(q+' (y/n) ');const l=os.line();return typeof l==='string'&&/^\s*y/i.test(l);};
let cat=null;const catalog=()=>{if(cat)return cat;os.mkdir(R);const r=os.net({op:'get',url:'pkg/index.json',path:IDX,quiet:1});cat=js(IDX,true);if(!cat)bad('一覧を取り寄せられません (ネットワークを確かめてください)');if(r<0)say('(つながらないので、前に取り寄せた一覧を使います)');return cat;};
// 名前の書き方から、取り寄せ先を決める
const where=s=>{let m;if(/^https?:\/\//.test(s))return/\.json$/.test(s)?{base:up(s)+'/',man:s,ext:1}:{arc:s,ext:1};if(/\.n9p$/.test(s))return{file:s,ext:1};if(NAME.test(s)){const p=catalog().packages.find(p=>p.name===s);if(p)return{arc:'pkg/'+p.file,sha:p.sha256,info:p};}
if(os.exists(s+'/neo9.json'))return{dir:s,ext:1};if(m=/^([\w.-]+)\/([\w.-]+?)((?:\/[\w.-]+)*?)(?:@([\w.\/-]+))?$/.exec(s))return{base:`https://raw.githubusercontent.com/${m[1]}/${m[2]}/${m[4]||'HEAD'}${m[3]}/`,ext:1};return null;};
const check=(m,s)=>{if(!m||typeof m!=='object')bad(`${s}: neo9.json がありません`);if(!NAME.test(m.name||''))bad(`${s}: name は英小文字、数字、- _ で 28 文字まで`);if(!m.version)bad(`${s}: version がありません`);for(const k of['bin','run','install'])if(m[k]&&(typeof m[k]!=='object'||Array.isArray(m[k])))bad(`${s}: ${k} の書き方が違います`);
for(const n of[...Object.keys(m.bin||{}),...Object.keys(m.run||{})])if(!/^[\w.+-]{1,28}$/.test(n))bad(`${s}: 命令の名前が使えません: ${n}`);for(const p of[...(m.files||[]),...Object.values(m.bin||{}),...Object.keys(m.install||{})])if(!okpath(p))bad(`${s}: 使えない場所: ${p}`);for(const p of Object.values(m.install||{}))if(!okpath(p)||!/^(LIB|DEFS|SAMPLES|SYS\/FONTS)\//.test(p))bad(`${s}: install で置けるのは LIB DEFS SAMPLES SYS/FONTS の下だけです: ${p}`);return m;};
const CORE={cc:['/h0/LIB/cc/version','cc'],sdl:['/h0/LIB/cc/sdlver','sdl']};
const need=(n,o,stack)=>{if(CORE[n]){const v=catalog().core?.[n];if(os.text(CORE[n][0])?.trim()!==v){const r=os.core(CORE[n][1]);if(r<0)bad(`${n} を入れられません`);}return;}const id=/\//.test(n)?null:n;if(id&&have(id))return;install(n,o,stack);};
function install(s,o,stack=[]){const w=where(s);if(!w)bad(`${s}: 見つかりません (pkg list で一覧)`);if(stack.includes(s))return;stack=[...stack,s];
const T=`${R}/.new.json`;let m,total=0;os.mkdir(R);if(w.arc||w.file){const r=os.net({op:'arc',url:w.arc,file:w.file&&(w.file[0]==='/'?w.file:os.cwd()+'/'+w.file),sha:w.sha,path:T,key:stack.length,what:w.info?.name||s});if(r<0)bad(`${s}: 取り寄せられません`);total=r;m=check(js(T),s);if(w.info&&m.name!==w.info.name)bad('一覧と中身が違います');}
else if(w.base){const r=os.net({op:'get',url:w.man||w.base+'neo9.json',path:T});if(r<0)bad(`${s}: neo9.json を取り寄せられません`);m=check(js(T),s);if(m.archive){if(!okpath(m.archive))bad('archive の場所が使えません');os.del(T);return install(w.base+m.archive,o,stack);}if(!m.files?.length)bad(`${s}: neo9.json に files がありません`);}
else m=check(js(w.dir+'/neo9.json'),s);
const old=have(m.name),was=recs(m.name);if(w.ext&&!o.y){say(`${m.name} ${m.version}  ${m.title||''}`);say(`  取り寄せ先: ${w.arc||w.file||w.base||w.dir}`);say(`  作者: ${m.author||'(書かれていません)'}   使う条件: ${m.license||'(書かれていません)'}`);for(const b of[].concat(m.build||[]))say('  入れるときに実行: '+b);say('  neo9 の公式の一覧にはないものです。neo9 のディスクの中のファイルは、読み書きできます。');if(!yes('入れますか?',o))os.exit(0);}
// ほかのものと名前がぶつからないか
const mine=new Set(was.out),other=new Map();for(const n of installed())if(n!==m.name)for(const f of recs(n).out)other.set(f.toLowerCase(),n);
const cmds=[...Object.keys(m.bin||{}),...Object.keys(m.run||{})],outs=[...cmds.map(c=>'/h0/CMDS/'+c),...Object.values(m.install||{}).map(p=>'/h0/'+p)];for(const f of outs)if(!mine.has(f)&&os.exists(f))bad(`${f} は、もうあります (${other.get(f.toLowerCase())||'neo9 のもの'})`);
for(const n of m.needs||[])need(n,o,stack);
const D=`${R}/${m.name}`;if(old)wipe(m.name,true);mkdirs(D);let files=[];
if(w.arc||w.file){const r=os.net({op:'put',dir:D,path:T,key:stack.length});if(r<0)bad(`${m.name}: 書き込めません (${os.errmsg(-r)})`);files=js(T);}
else for(const f of m.files||walk(w.dir)){const d=`${D}/${f}`;mkdirs(up(d));if(w.base){os.print(`\r  ${f}\x1b[K`);const r=os.net({op:'get',url:w.base+f.split('/').map(encodeURIComponent).join('/'),path:d,quiet:1});if(r<0){say('');bad(`${f} を取り寄せられません`);}}else{const b=os.read(w.dir+'/'+f);if(!b)bad(`${f} がありません`);os.write(d,b,attr(b));}files.push(f);}
if(w.base)os.print('\r\x1b[K');const before=new Set(walk(D));os.write(D+'/neo9.json',JSON.stringify(m,null,1)+'\n');const rec={files:[...files,'neo9.json','.files'],out:[],from:w.ext?s:'neo9'};const save=()=>os.write(D+'/.files',JSON.stringify(rec));save();
for(const b of[].concat(m.build||[])){say('  '+b);os.chdir(D);const st=os.fork('shell',['-c',b]);if(st&255)bad(`${m.name}: 組み立てに失敗しました`);}
for(const f of walk(D))if(!before.has(f)&&!rec.files.includes(f))rec.files.push(f);save();
for(const[c,f]of Object.entries(m.bin||{})){const b=os.read(`${D}/${f}`);if(!b)bad(`${f} がありません`);const d='/h0/CMDS/'+c;rec.out.push(d);save();if(b[0]===0&&b[1]===97&&!marked(b)){os.write(R+'/.w.wasm',b);const e=os.fork('fixmod',[R+'/.w.wasm',d]);os.del(R+'/.w.wasm');if(e&255)bad(`${f}: モジュールにできません`);}else{const r=os.write(d,b,0x2f);if(r<0)bad(`${d}: ${os.errmsg(-r)}`);}}
for(const[c,l]of Object.entries(m.run||{})){const d='/h0/CMDS/'+c;rec.out.push(d);save();os.write(d,`* ${m.name} (pkg が作ったもの)\nchd ${D}\n${l} $1 $2 $3 $4 $5 $6 $7 $8 $9\n`,0x2f);}
for(const[f,p]of Object.entries(m.install||{})){const b=os.read(`${D}/${f}`),d='/h0/'+p;if(!b)bad(`${f} がありません`);mkdirs(up(d));rec.out.push(d);save();os.write(d,b,attr(b));}
os.del(T);say(`${m.name} ${m.version} を入れました`+(old&&old.version!==m.version?` (前は ${old.version})`:''));if(stack.length===1){if(cmds.length)say(`  実行: ${cmds.join('  ')}`);if(m.usage)for(const l of[].concat(m.usage))say('  '+l);}}
const attr=b=>b[0]===0&&b[1]===97&&b[2]===115&&b[3]===109?0x2f:0x0b,marked=b=>b[8]===0&&String.fromCharCode(...b.slice(11,15))==='neo9';
function walk(d,p=''){const r=[];for(const f of os.list(d+(p?'/'+p:''))||[]){const n=p?p+'/'+f.name:f.name;if(f.name==='.'||f.name==='..')continue;if(f.dir)r.push(...walk(d,n));else r.push(n);}return r;}
function wipe(n,quiet){const D=`${R}/${n}`,r=recs(n);for(const f of r.out)os.del(f);for(const f of r.files)os.del(`${D}/${f}`);const dirs=new Set();for(const f of r.files){let p=f;while(p.includes('/')){p=up(p);dirs.add(p);}}for(const d of[...dirs].sort((a,b)=>b.length-a.length))os.del(`${D}/${d}`);if(quiet)return;const left=walk(D);if(!left.length)os.del(D);else say(`  ${D} に、使っている間にできたファイルが残っています: ${left.slice(0,6).join(' ')}${left.length>6?' ...':''}`);}
const A=os.args.filter(a=>a!=='-y'),O={y:os.args.includes('-y')},[c,...a]=A;const USE=`pkg list [言葉]        一覧 (言葉でしぼる)
pkg install 名前...    入れる (pkg 名前 でも同じ)
pkg remove 名前...     消す
pkg update [名前...]   新しい版にする
pkg info 名前          説明
pkg new 名前           自分のパッケージのひな形を作る
pkg make ディレクトリ  1 つのファイル (.n9p) にまとめる
名前には、公式の一覧の名前のほか、GitHub の「持ち主/リポジトリー」、.n9p の URL やファイル、ディレクトリも使えます。`;
if(!c||c==='help')say(USE);
else if(c==='list'){const k=(a[0]||'').toLowerCase(),C=catalog(),mine=installed();const rows=C.packages.filter(p=>(p.name+' '+p.title).toLowerCase().includes(k)).map(p=>{const h=have(p.name);return[h?h.version===p.version?'入':'新':'',p.name,p.version,size(p.size),p.title];});for(const n of mine)if(!C.packages.some(p=>p.name===n)&&n.includes(k)){const h=have(n);rows.push(['入',n,h.version,'',h.title||'']);}for(const r of rows)say(pad(r[0],3)+pad(r[1],14)+pad(r[2],10)+' '.repeat(Math.max(0,8-r[3].length))+r[3]+'  '+r[4]);if(!rows.length)say('見つかりません');}
else if(c==='install'||c==='add'){if(!a.length)bad('名前を書いてください');for(const s of a){const h=NAME.test(s)&&have(s);if(h&&catalog().packages.find(p=>p.name===s)?.version===h.version){say(`${s} ${h.version} は、もう入っています`);continue;}install(s,O);}}
else if(c==='remove'||c==='rm'){for(const n of a){if(!have(n)){bad(`${n} は入っていません`);}const d=installed().filter(x=>x!==n&&!a.includes(x)&&(have(x).needs||[]).includes(n));if(d.length)bad(`${n} は ${d.join(' ')} が使っています`);wipe(n);say(`${n} を消しました`);}}
else if(c==='update'){let k=0;for(const n of a.length?a:installed()){const h=have(n);if(!h)bad(`${n} は入っていません`);const from=recs(n).from,p=catalog().packages.find(p=>p.name===n);if(from!=='neo9'){if(a.length){install(from,O);k++;}continue;}if(p&&p.version!==h.version){install(n,O);k++;}}if(!k)say('どれも新しい版です');}
else if(c==='info'){const n=a[0]||bad('名前を書いてください'),h=have(n),p=catalog().packages.find(p=>p.name===n),m=h||p;if(!m)bad(`${n}: 見つかりません`);say(`${n} ${m.version}  ${m.title||''}`);if(m.about)for(const l of[].concat(m.about))say('  '+l);if(m.usage)for(const l of[].concat(m.usage))say('  '+l);say(`  使う条件: ${m.license||'-'}   もと: ${m.home||'-'}`);if(m.needs?.length)say('  必要なもの: '+m.needs.join(' '));say(h?`  入っています (${R}/${n}、${recs(n).from==='neo9'?'公式の一覧':recs(n).from})`:`  入っていません (${size(p.size)})`);}
else if(c==='new'){const n=a[0];if(!NAME.test(n||''))bad('名前は英小文字、数字、- _ で 28 文字まで');if(os.exists(n))bad(`${n} は、もうあります`);os.mkdir(n);os.write(n+'/neo9.json',JSON.stringify({name:n,version:'1.0',title:'短い説明',author:'あなたの名前',license:'MIT',needs:['cc'],files:[n+'.c'],build:[`cc ${n}.c -o ${n}`],bin:{[n]:n}},null,1)+'\n');os.write(`${n}/${n}.c`,`#include <stdio.h>\n\nint main(void)\n{\n    puts("${n} が動きました");\n    return 0;\n}\n`);say(`${n}/ に neo9.json と ${n}.c を作りました`);say(`  試す:   pkg install ${n}/ ; ${n}`);say(`  配る:   ${n}/ の中身を GitHub のリポジトリーに置くと、だれでも  pkg install 持ち主/リポジトリー  で入れられます`);}
else if(c==='make'){const d=(a[0]||'').replace(/\/$/,'');if(!d)bad('ディレクトリを書いてください');const m=check(js(d+'/neo9.json'),d);const f=(m.files||walk(d).filter(f=>f!=='neo9.json'&&!/\.n9p$|^\.files$/.test(f)));for(const x of f)if(!os.exists(`${d}/${x}`))bad(`${x} がありません`);const o=a[1]||`${m.name}-${m.version}.n9p`,abs=p=>p[0]==='/'?p:os.cwd()+'/'+p;const r=os.net({op:'make',dir:abs(d),files:['neo9.json',...f.filter(x=>x!=='neo9.json')],path:abs(o)});if(r<0)bad(`${o}: ${os.errmsg(-r)}`);say(`${o}  ${size(r)}  (${f.length+1} ファイル)`);}
else if(where(c)){install(c,O);for(const s of a)install(s,O);}
else bad(`${c}: 知らない命令か、一覧にない名前です (pkg で使い方、pkg list で一覧)`);
