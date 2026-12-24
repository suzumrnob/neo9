// m2: neo9 での入り口。 m2 [-o 名前] [-c] ファイル.mod
const M=globalThis.M2,DIR='/h0/LIB/m2/',LIB=new Set(['InOut','FileSystem','OS9','Terminal','MathLib0','Storage','Loader','Gfx','Snd','G3']),SRC=['Strings','RealInOut'];
const a=[...os.args];let out=null,emit=false,f=null,chk=true;while(a.length){const x=a.shift();if(x==='-o')out=a.shift();else if(x==='-c')emit=true;else if(x==='-r')chk=false;else if(x[0]!=='-')f=x;}
if(!f){os.print('Usage: m2 [-o name] [-r] [-c] file.mod     (-r: no run-time checks, -c: show the C code)\n');os.exit(0);}
let src=os.text(f);if(src===null&&!/\.\w+$/.test(f))src=os.text(f+='.mod');if(src===null){os.eprint(`${f}: ${os.err(216)}`);os.exit(0x100|216);}
const here=f.includes('/')?f.replace(/[^/]*$/,''):'';
const get=n=>{for(const d of[here,DIR]){const t=os.text(d+n);if(t!==null)return{src:t,file:d+n};}return null;};
const r=M.make(src,{file:f,def:n=>get(n+'.def')?.src??null,mod:n=>get(n+'.mod'),lib:LIB,srclib:SRC,check:chk});
if(r.errs.length){const e=r.errs[0],t=e.file===f?src:os.text(e.file)??os.text(DIR+e.file),l=t&&t.split('\n')[e.line-1];os.eprint(`${e.file}:${e.line}: error: ${M.emsg(e)}\n${l?'  '+l.trim()+'\n':''}  ${M.emsg(e,true)}\n`);os.exit(0x101);}
if(emit){os.print((r.c||'')+r.extra.map(x=>`\n/* ===== ${x.name} ===== */\n`+x.c).join(''));os.exit(0);}
const FL=['-w','-fwrapv','-fno-strict-aliasing','-Wno-int-conversion','-Wno-incompatible-function-pointer-types','-Wno-incompatible-pointer-types'];os.mkdir('/h0/TMP');
const cc=(c,o,x)=>{const t=`/h0/TMP/m2-${os.id}.c`;os.write(t,c);const s=os.fork('cc',[t,'-o',o,...FL,...x]);os.del(t);if(s)os.exit(s);};
const lib=n=>{const D=get(n+'.def');return D?[...D.src.replace(/\(\*[^]*?\*\)/g,'').matchAll(/PROCEDURE\s+(\w+)/g)].map(m=>`${n}_${m[1]}`):[];};
if(r.c){const ex=r.host?['_m2es','InOut_Done','InOut_termCH',...r.ex,...[...LIB].flatMap(lib)]:[];cc(r.c,out||here+r.name,ex.length?['-Wl,'+[...new Set(ex)].map(e=>'--export='+e).join(',')]:[]);}
for(const x of r.extra){cc(x.c,here+x.name,['-sub']);os.eprint(`(${x.name}: made as a separate module)\n`);}
os.exit(0);
