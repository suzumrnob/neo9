// 9eye: マウスのほうを向く、竜の子「キュー」
export default async(k,fs)=>{const D=k.here('');k.put('9eye.c',D+'9eye.c');await k.run('cc 9eye.c -lGL -o 9eye');k.file('9eye');k.file('9eye.c',D+'9eye.c');k.file('LICENSE','LICENSE');
// 9eye の中に組み込まれる C の標準の部品の条件
for(const f of['wasi-libc-LICENSE','wasi-libc-MIT','wasi-libc-musl-COPYRIGHT','llvm-LICENSE'])k.file(`LICENSES/${f}.txt`,`LICENSES/${f}.txt`);k.file('LICENSES/README.md',D+'LICENSES.md');
return{version:'0.1',title:'9eye (マウスのほうを向く、竜の子キュー)',license:'MIT',home:'https://github.com/suzumrnob/neo9',author:'suzumrnob',bin:{'9eye':'9eye'},
about:['卵の殻から半分出たキューが、マウスのほうを向きます。目は動かず、体ごと向き直ります。','描くのは向きが変わる間だけで、1 秒に 20 コマまでです。3D を描ける GPU が要ります。'],
usage:['9eye                  Esc か × で閉じる','9eye &                端末を使いながら']};};
