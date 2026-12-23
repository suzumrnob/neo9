// 標準の webgpu.h を読んで、3 つのものを作る (組み立てるときに動く)
//   wgpu_auto.h … モジュール用の C。構造体の写し方の表、そのまま GPU 係に渡すだけの関数、関数の一覧
//   wgops.js    … GPU 係 (wgpu.js) が読む、命令の番号と、構造体・名前の表
//   webgpu.h が新しくなったら、差し替えて組み立て直す。関数の並び (表) が変わるので、WGVER も上がる
import fs from 'node:fs';
const cap=s=>s[0].toLowerCase()+s.slice(1);
export const load=f=>{const h=fs.readFileSync(f,'utf8').replace(/\/\*[\s\S]*?\*\//g,'').replace(/\/\/.*$/gm,'').replace(/WGPU_(NULLABLE|STRUCTURE_ATTRIBUTE|ENUM_ATTRIBUTE|FUNCTION_ATTRIBUTE|OBJECT_ATTRIBUTE)/g,' ');
const enums={},structs={},objs=new Set(),flags=new Set(),fns=[];
for(const m of h.matchAll(/typedef enum WGPU(\w+) \{([^}]*)\}/g)){const v={};for(const x of m[2].matchAll(/WGPU\w+?_(\w+)\s*=\s*(0x[0-9a-f]+)/gi))if(x[1]!=='Force32')v[+x[2]]=x[1];enums[m[1]]=v;}
for(const m of h.matchAll(/typedef struct WGPU\w+Impl\s*\*\s*WGPU(\w+)/g))objs.add(m[1]);
for(const m of h.matchAll(/typedef WGPUFlags WGPU(\w+);/g))flags.add(m[1]);
for(const m of h.matchAll(/(?:typedef )?struct WGPU(\w+) \{([^}]*)\}/g))structs[m[1]]=m[2].split(';').map(s=>s.trim().replace(/\s+/g,' ')).filter(Boolean).map(s=>{const x=/^(.*?)(\w+)$/.exec(s);return{t:x[1].trim().replace(/ const/g,'').replace(/ \*/g,'*').replace(/^struct /,''),n:x[2]};});
for(const m of h.matchAll(/WGPU_EXPORT\s+([\w ]+?\s?\*?)\s*wgpu(\w+)\(([^)]*)\)/g))fns.push({ret:m[1].trim().replace(/\s+/g,' '),n:m[2],args:m[3].trim()==='void'?[]:m[3].split(',').map(a=>{a=a.trim().replace(/\s+/g,' ');const x=/^(.*?)(\w+)$/.exec(a);return{c:x[1].trim(),t:x[1].trim().replace(/ const/g,'').replace(/ \*/g,'*').replace(/^struct /,''),n:x[2]};})});
return{enums,structs,objs,flags,fns};};
// 名前を、JavaScript の WebGPU の綴りに直す
const SP={RG11B10UfloatRenderable:'rg11b10ufloat-renderable',BGRA8UnormStorage:'bgra8unorm-storage',Depth32FloatStencil8:'depth32float-stencil8',ShaderF16:'shader-f16',TextureCompressionBC:'texture-compression-bc',TextureCompressionBCSliced3D:'texture-compression-bc-sliced-3d',TextureCompressionETC2:'texture-compression-etc2',TextureCompressionASTC:'texture-compression-astc',TextureCompressionASTCSliced3D:'texture-compression-astc-sliced-3d',TextureFormatsTier1:'texture-formats-tier1',TextureFormatsTier2:'texture-formats-tier2',AtomicVec2uMinMax:'atomic-vec2u-min-max',Unorm8x4BGRA:'unorm8x4-bgra',Unorm10_10_10_2:'unorm10-10-10-2',Snorm10_10_10_2:'snorm10-10-10-2'};
const tf=s=>{let q=s.endsWith('Srgb')?'-srgb':'';if(q)s=s.slice(0,-4);let m;if(m=/^BC(\d)H?(RGBA|RG|RGB|R)?(\w+)$/.exec(s)){const h=s[3]==='H'?'h':'';return'bc'+m[1]+h+'-'+s.slice(3+h.length).replace(/(Unorm|Snorm|Ufloat|Float)$/,'-$1').toLowerCase()+q;}if(m=/^(ETC2|EAC)(\w+)$/.exec(s))return(m[1]+'-'+m[2]).toLowerCase()+q;if(m=/^ASTC(\d+x\d+)Unorm/.exec(s))return'astc-'+m[1]+'-unorm'+q;return s.replace(/(Plus|Float)Stencil8/,'$1-stencil8').toLowerCase()+q;};
export const js=(e,n)=>n==='Undefined'||n==='BindingNotUsed'?null:SP[n]??(e==='TextureFormat'?tf(n):/^\d/.test(n)?n.replace(/Array/,'-array').toLowerCase():n.replace(/([a-z0-9])([A-Z])/g,'$1-$2').toLowerCase());
const AL={uint64_t:[8,8],double:[8,8],int64_t:[8,8],uint32_t:[4,4],int32_t:[4,4],float:[4,4],size_t:[4,4],uint16_t:[2,2],WGPUBool:[4,4],WGPUStringView:[8,4]};
export const make=A=>{const{enums,structs,objs,flags,fns}=A,S={};
const size=t=>{if(t.endsWith('*'))return[4,4];if(AL[t])return AL[t];const n=t.slice(4);if(enums[n]||objs.has(n))return[4,4];if(flags.has(n))return[8,8];if(structs[n])return lay(n);return[4,4];};
const lay=n=>{if(S[n])return S[n].z;let o=0,a=1;const f=[];S[n]={f};for(const m of structs[n]){const[z,l]=size(m.t);o=(o+l-1)&-l;f.push({...m,o});o+=z;a=Math.max(a,l);}return S[n].z=[(o+a-1)&-a,a];};
for(const n in structs)lay(n);
const names=Object.keys(S).filter(n=>!/Callback|^StringView$/.test(n)),id=new Map(names.map((n,i)=>[n,i]));
// ----- C の側: 構造体の中の、指しているものの表 (埋め込まれた構造体は平らにする) -----
const elem=t=>{const n=t.slice(4);return AL[t]?['V',AL[t][0]]:objs.has(n)?['O',4]:enums[n]?['V',4]:structs[n]&&id.has(n)?['A',id.get(n)]:null;};
const walk=(n,b=0)=>S[n].f.flatMap((m,i)=>{const t=m.t,k=t.slice(4),o=b+m.o;if(t==='WGPUStringView')return[['s',o,0,0]];if(objs.has(k))return[['H',o,0,0]];if(t==='WGPUChainedStruct*')return[['C',o,0,0]];if(t.endsWith('*')){const e=elem(t.slice(0,-1)),p=S[n].f[i-1];if(!e)return[['0',o,0,0]];const cnt=p&&/(Count|codeSize)$/.test(p.n)?b+p.o:-1;return[[e[0],o,cnt,e[1]]];}if(structs[k]&&id.has(k))return walk(k,o);return[];});
let c='// 組み立てで作られる (wgpu/api.mjs)\ntypedef struct{char k;short off,cnt,x;}Fld;\n';
for(const n of names)c+=`static const Fld f_${n}[]={${walk(n).map(f=>`{'${f[0]}',${f[1]},${f[2]},${f[3]}}`).concat('{0}').join(',')}};\n_Static_assert(sizeof(WGPU${n})==${S[n].z[0]},"${n}");${S[n].f.map(m=>`_Static_assert(__builtin_offsetof(WGPU${n},${m.n})==${m.o},"${n}.${m.n}");`).join('')}\n`;
c+=`static const struct{const Fld*f;int size;}ST[]={${names.map(n=>`{f_${n},${S[n].z[0]}}`).join(',')}};\nenum{${names.map((n,i)=>`S_${n}=${i}`).join(',')}};\n`;
c+=`static int chain(u32 s){switch(s){${Object.entries(enums.SType).map(([v,n])=>id.has(n)?`case ${v}:return S_${n};`:'').join('')}}return-1;}\n`;
// ----- 関数 -----
const HAND=/^(CreateInstance|Get|Adapter|Instance|Surface|Supported|Buffer(?!SetLabel)|QueueWrite|QueueOnSub|Device(Get|Has|Pop|Destroy|Create(Buffer|ShaderModule|Texture)$)|\w+Async$|ShaderModuleGet|QuerySetGet|Texture(Get|CreateView$)|ExternalTexture|\w+(AddRef|Release)$)/;
const ops=[],L=[];
for(const f of fns){const own=[...objs].filter(o=>f.n.startsWith(o)).sort((a,b)=>b.length-a.length)[0];if(HAND.test(f.n)||!own)continue;
const ret=f.ret.startsWith('WGPU')?f.ret.slice(4):'';let sp='',body='',w=ret?1:0;const pre=[];
for(let i=0;i<f.args.length;i++){const a=f.args[i],k=a.t.slice(4),nx=f.args[i+1];const put=(s,...e)=>{sp+=s;for(const x of e)body+=`p[${w++}]=${x};`;};
if(objs.has(k))put('o',`oid(${a.n})`);else if(enums[k])put(`e(${k})`,a.n);else if(a.t==='uint32_t')put('u',a.n);else if(a.t==='int32_t')put('i',a.n);else if(a.t==='float'){sp+='f';body+=`((float*)p)[${w++}]=${a.n};`;}else if(a.t==='uint64_t')put('U',`(u32)${a.n}`,`(u32)(${a.n}>>32)`);else if(a.t==='WGPUStringView')put('s',`strv(${a.n})`,`svl(${a.n})`);
else if(a.t==='size_t'&&nx?.t.endsWith('*')){const e=elem(nx.t.slice(0,-1));put(e[0]==='O'?'O':'V',a.n,e[0]==='O'?`objs((void*)${nx.n},${a.n})`:`blob(${nx.n},${a.n}*4)`);i++;}
else if(a.t==='void*')put('D',`blob(${a.n},${nx.n})`,nx.n),i++;else if(a.t.endsWith('*'))put(`S(${a.t.slice(4,-1)})`,`cps(${a.n},S_${a.t.slice(4,-1)})`);else if(flags.has(k))put('U',`(u32)${a.n}`,`(u32)(${a.n}>>32)`);else throw new Error(f.n+' '+a.t);}
const m=cap(f.n.slice(own.length)).replace(/^createCommandEncoder$/,'createCommandEncoder');ops.push([f.n,m,ret,sp]);
L.push(`API(${f.ret},wgpu${f.n},(${f.args.map(a=>a.c+' '+a.n).join(',')})){${ret?`Obj*r=mk(K_${ret});`:''}u32*p=cbeg(OP_${f.n},${w});${ret?'p[0]=r->id;':''}${body}cend();${ret?'return(void*)r;':''}}`);}
c+=`enum{${[...objs].map(o=>'K_'+o).join(',')}};\n#define WG_OPS(X) ${ops.map(o=>`X(OP_${o[0]})`).join('')}\n#define WG_AUTO \\\n${L.join(' \\\n')}\n#define WG_REFS \\\n${[...objs].map(o=>`API(void,wgpu${o}AddRef,(WGPU${o} o)){ref((void*)o);}API(void,wgpu${o}Release,(WGPU${o} o)){rel((void*)o);}`).join(' \\\n')}\n`;
c+=`#define WG_FUNCS(X) \\\n${fns.map(f=>`X(${f.ret},wgpu${f.n},(${f.args.map(a=>a.c+' '+a.n).join(',')||'void'}),(${f.args.map(a=>a.n).join(',')}))`).join(' \\\n')}\n`;
// ----- JavaScript の側 -----
const fld=n=>S[n].f.flatMap((m,i)=>{const t=m.t,k=t.slice(4);if(m.n==='nextInChain'||m.n==='chain')return[];const p=S[n].f[i+1];if(/(Count|codeSize)$/.test(m.n)&&p?.t.endsWith('*'))return[];
if(t==='WGPUStringView')return[[m.n,'s',m.o]];if(objs.has(k))return[[m.n,'o',m.o]];if(k==='OptionalBool')return[[m.n,'q',m.o]];if(enums[k])return[[m.n,'e',m.o,k]];if(flags.has(k)||t==='uint64_t')return[[m.n,'U',m.o]];if(t.endsWith('*')){const e=t.slice(4,-1),q=S[n].f[i-1],cn=q&&/(Count|codeSize)$/.test(q.n)?q.o:-1;if(!elem(t.slice(0,-1)))return[];return[[m.n,objs.has(e)?'O':enums[e]?'E':structs[e]?(cn<0?'P':'A'):'V',m.o,e,cn]];}
if(structs[k])return id.has(k)?[[m.n,'S',m.o,k]]:[];return[[m.n,{uint32_t:'u',int32_t:'i',float:'f',double:'d',WGPUBool:'b',size_t:'u',uint16_t:'h'}[t],m.o]];});
const J={stype:Object.fromEntries(Object.entries(enums.SType).filter(([,n])=>id.has(n))),ops,structs:Object.fromEntries(names.map(n=>[n,[S[n].z[0],fld(n),+(S[n].f[0]?.n==='nextInChain')]])),enums:Object.fromEntries(Object.entries(enums).filter(([n])=>!/Status|SType|CallbackMode/.test(n)).map(([n,v])=>[n,Object.fromEntries(Object.entries(v).map(([i,x])=>[i,js(n,x)]))]))};
return{c,js:'// 組み立てで作られる (wgpu/api.mjs)。WebGPU の命令と構造体の表\nexport const WG='+JSON.stringify(J)+';\n'};};
