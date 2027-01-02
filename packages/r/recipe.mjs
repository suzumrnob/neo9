// R へのつなぎ (仲介ソフト): mruby・Goose・C から R (統計とグラフ) を使う。R そのものは入っていない: 使うときに、ブラウザーが webR の配り元から読む (webr.js)
export default async(k,fs)=>{const D=k.here(''),own=['r.rb','r.goose','r.h','rlib.c','rview.c','r3view.c'];for(const f of own)if(/\.c$/.test(f))k.put(f,D+f);
await k.run('cc -sub rlib.c -o rlib');await k.run('cc rview.c -o rview');await k.run('cc r3view.c -o r3view');for(const f of['rlib','rview','r3view'])k.file(f);
for(const f of own)k.file(f,D+f);for(const f of fs.readdirSync(D+'samples').sort())k.file('samples/'+f,D+'samples/'+f);k.file('LICENSE','LICENSE');
// rlib、rview、r3view の中に組み込まれる C の標準の部品の条件
for(const f of['wasi-libc-LICENSE','wasi-libc-MIT','wasi-libc-musl-COPYRIGHT','llvm-LICENSE'])k.file(`LICENSES/${f}.txt`,`LICENSES/${f}.txt`);k.file('LICENSES/README.md',D+'LICENSES.md');
return{version:'0.4',title:'R へのつなぎ (統計とグラフの R を使うための仲介ソフト。R 本体は入っていません)',license:'MIT',home:'https://github.com/suzumrnob/neo9',author:'suzumrnob',bin:{rlib:'rlib',rview:'rview',r3view:'r3view'},
about:['これは R ではなく、mruby・Goose・C から R を使うための仲介ソフトです。R 本体は、使うときに、webR 0.6.0 (R 4.6.0) を https://webr.r-wasm.org/ から読みます。初めは約 12 MB で、インターネットが要ります。','3 次元のグラフは neo9 が描きます。引っぱると回ります。','mruby から使うなら pkg mruby、Goose から使うなら pkg goose も入れてください。','家賃と気温の見本の数字は、作ったものです。'],
usage:['mirb /h0/PKG/r/samples/kaiwa.rb        会話 (平均、相関、回帰)','mruby /h0/PKG/r/samples/yachin.rb      表を読んで、3 次元の図に (自分の表.csv も渡せる)','mruby /h0/PKG/r/samples/houkei.rb 32 ! mruby /h0/PKG/r/samples/fourier.rb    方形波を sin に分けて、足して戻す','mruby /h0/PKG/r/samples/kazan.rb       火山 (3 次元)','goose /h0/PKG/r/samples/namae.goose   Goose から、R の関数を名前で','goose /h0/PKG/r/samples/ten_to_men.goose   Goose から','cc -I/h0/PKG/r /h0/PKG/r/samples/namae.c /h0/PKG/r/rlib.c -o namae; namae   C から、R の関数を名前で    くわしくは help r']};};
