// pascal: neo9 での入り口。 pascal [-o 名前] [-c] ファイル.pas
const T=globalThis.TP;const a=[...os.args];let out=null,emit=false,f=null;while(a.length){const x=a.shift();if(x==='-o')out=a.shift();else if(x==='-c')emit=true;else if(x[0]!=='-')f=x;}
if(!f){os.print('Usage: pascal [-o name] [-c] file.pas     (-c: show the C code)\n');os.exit(0);}
let src=os.text(f);if(src===null&&!/\.\w+$/.test(f))src=os.text(f+='.pas');if(src===null){os.eprint(`${f}: ${os.err(216)}`);os.exit(0x100|216);}
const r=T.compile(src,{file:f,include:n=>os.text(f.replace(/[^/]*$/,'')+n)??os.text(n)??os.text('/h0/DEFS/'+n)});
if(r.errs.length){const e=r.errs[0];os.eprint(`${e.file}:${e.line}:${e.col}: Error ${e.n}: ${e.msg}\n  ${e.text}\n  ${' '.repeat(Math.max(0,e.col-1))}^\n${e.ja?`  ${e.ja}\n`:''}`);os.exit(0x101);}
if(emit){os.print(r.c);os.exit(0);}
os.mkdir('/h0/TMP');const t=`/h0/TMP/pas-${os.id}.c`;os.write(t,r.c);const s=os.fork('cc',[t,'-o',out||f.split('/').pop().replace(/\.[^.]*$/,''),'-w','-fwrapv','-fno-strict-aliasing']);os.del(t);os.exit(s);
