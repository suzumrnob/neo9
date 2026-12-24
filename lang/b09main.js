// basic09: neo9 での入り口。ファイル名があればコンパイル、なければ対話
const B=globalThis.B09,dec=new TextDecoder(),HDR=['-w','-fwrapv','-fno-strict-aliasing'];
const tmp=`/h0/TMP/b09-${os.id}.c`;
const cc=(b,out,sub)=>{os.mkdir('/h0/TMP');os.write(tmp,b.c);const st=os.fork('cc',[tmp,'-o',out,...HDR,...(sub?['-sub']:[])]);os.del(tmp);return st;};
// 番号の行の下に、日本語の説明を足す
const ja=x=>{const m=/^ERROR #(\d+)/.exec(x),t=m&&(B.MSG[+m[1]]?.[1]||(m[1]==='216'?'その名前のファイルはありません。つづりを確かめてください':''));return t?x+'\n  '+t:x;};
const say=l=>{for(const x of l)os.eprint(ja(x)+'\n');};
const errs=(ps,b)=>{const w=new B.Work();w.ps=ps;return w.errs(b).map(x=>x.slice(1));};
const a=[...os.args];let out=null,sub=false,emit=false;const files=[];while(a.length){const x=a.shift();if(x==='-o')out=a.shift();else if(x==='-sub')sub=true;else if(x==='-c')emit=true;else if(x[0]==='-'){os.eprint('Usage: basic09 [-o name] [-sub] [-c] [file.b09 [procedure]]\n');os.exit(1);}else files.push(x);}
if(files.length){const t=os.text(files[0]);if(t===null){os.eprint(`${files[0]}: ${os.err(216)}`);os.exit(0x100|216);}const ps=B.split(t);if(!ps.length){os.eprint(`${files[0]}: No procedures in the file\n  手続きがありません。PROCEDURE 名前 で始めてください\n`);os.exit(0x101);}
const n=files[1]||B.mainOf(ps),b=B.build(ps,n,{sub});if(b.errs.length){say(errs(ps,b));os.exit(0x101);}if(emit){os.print(b.c);os.exit(0);}
for(const m of b.miss)if(!/^(gfx|snd|g3)$/i.test(m))os.eprint(`(${m}: not in this file - it will be linked when the program runs)\n`);const base=files[0].split('/').pop().replace(/\.[^.]*$/,'');os.exit(cc(b,out||(sub?n.toLowerCase():base),sub));}
// ----- 対話 -----
const W=new B.Work();let last='',P='B:';const RUN=`/h0/TMP/b09run-${os.id}`;os.print('BASIC09 for neo9  (E name: edit, RUN, LIST, SAVE, LOAD, PACK, BYE)\n');
const io={rd:n=>os.text(n),wr:(n,t)=>{const r=os.write(n,t);if(r<0)throw os.err(-r).trimEnd();}};
const bye=()=>{os.del(RUN);os.exit(0);};
for(;;){os.print(P);const l=os.line();if(l===-1){os.print('\n');continue;}if(l===null)bye();for(const r of W.cmd(l,io)){const k=r[0],x=r.slice(1);if(k==='=')os.print(ja(x)+'\n');else if(k==='p')P=x;else if(k==='q')bye();else if(k==='c'||k==='x'){const e=os.chdir(x,k==='x');if(e<0)os.print(os.err(-e));}else if(k==='!'){os.fork('shell',['-c',x]);}
else if(k==='r'){if(W.b.c!==last){last='';if(cc(W.b,RUN))continue;last=W.b.c;}os.fork(RUN,JSON.parse(x));}else if(k==='k'){if(!cc(W.b,x))os.print(x+' written\n');}}P=W.mode==='E'?'E:':'B:';}
