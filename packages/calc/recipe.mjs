// calc: CSV を読み書きする、小さな表
export default async(k,fs)=>{const D=k.here('');for(const f of['sheet.h','calc.c'])k.put(f,D+f);await k.run('cc calc.c -o calc');k.file('calc');for(const f of['sheet.h','calc.c'])k.file(f,D+f);for(const f of fs.readdirSync(D+'samples').sort())k.file('samples/'+f,D+'samples/'+f);k.file('LICENSE','LICENSE');
// calc の中に組み込まれる C の標準の部品の条件
for(const f of['wasi-libc-LICENSE','wasi-libc-MIT','wasi-libc-musl-COPYRIGHT','llvm-LICENSE'])k.file(`LICENSES/${f}.txt`,`LICENSES/${f}.txt`);k.file('LICENSES/README.md',D+'LICENSES.md');
return{version:'0.1',title:'calc (CSV の小さな表)',license:'MIT',home:'https://github.com/suzumrnob/neo9',author:'suzumrnob',bin:{calc:'calc'},
about:['升目に数字や =A1*B1 のような式を入れて、CSV で保存します。','パイプの途中で開くと、直した表の答えが次の命令へ渡ります。','書式、グラフ、複数のシートはありません。グラフは r パッケージでどうぞ。'],
usage:['calc hyou.csv                         開く (なければ新しい表)','calc /h0/PKG/calc/samples/kaimono.csv ! mruby /h0/PKG/calc/samples/takai.rb    直して、次の命令へ渡す','calc -p hyou.csv                      窓を出さずに、式を答えに変えて出す','式: + - * / ^ %  SUM AVERAGE MIN MAX COUNT ROUND INT ABS SQRT   $A$1 は写してもずれない','Ctrl+S 保存   Ctrl+Z 戻す   Ctrl+C Ctrl+V 写す   F2 直す   Esc 閉じる']};};
