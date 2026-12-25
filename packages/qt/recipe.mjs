// Qt 6.8.3 (Core、Gui、Widgets、Xml)。組み立ては qt/README.md のとおり、機械の側で済ませておく:  ext/qtinst/qt (cmake --install の出力)、ext/qtn9 (moc など)
import {execFileSync} from 'node:child_process';
export default async(k,fs,path)=>{const I=k.src('qtinst/qt/'),B=k.src('qtn9/'),Q=path.resolve('qt')+'/',W=k.src('wsdk/wasi-sdk-32.0-x86_64-linux/bin/');
for(const l of['Core','Gui','Widgets','Xml','BundledFreetype','BundledHarfbuzz','BundledLibjpeg','BundledLibjpeg12bits','BundledLibjpeg16bits','BundledLibpng','BundledPcre2','BundledZLIB'])k.file(`lib/libQt6${l}.a`,`${I}lib/libQt6${l}.a`);
for(const p of['platforms/libqneo9','imageformats/libqjpeg','imageformats/libqgif','imageformats/libqico'])k.file('lib/'+p.split('/')[1]+'.a',`${I}plugins/${p}.a`);
// 使い始めの登録 (見た目の絵、窓や画像の係) を 1 つの .o にまとめる
const objs=[];const walk=d=>{for(const f of fs.readdirSync(d,{withFileTypes:true}))f.isDirectory()?walk(d+'/'+f.name):f.name.endsWith('_init.cpp.o')&&!/example_icons/.test(f.name)&&objs.push(d+'/'+f.name);};walk(I+'lib/objects-Release');walk(I+'plugins');execFileSync(W+'clang',['--target=wasm32-wasip1','-O2','-ffreestanding','-c',Q+'stub.c','-o','/tmp/n9stub.o']);execFileSync(W+'wasm-ld',['-r','-o','/tmp/n9qt.o',...objs,'/tmp/n9stub.o']);k.file('lib/n9qt.o','/tmp/n9qt.o');
for(const m of['QtCore','QtGui','QtWidgets','QtXml'])for(const f of fs.readdirSync(I+'include/'+m,{withFileTypes:true}))if(f.isFile())k.file(`include/${m}/${f.name}`,`${I}include/${m}/${f.name}`);
for(const t of['moc','uic','rcc'])k.file('bin/'+t,B+`libexec/${t}.wasm`);
k.put('qt.c',Q+'tools/qt.c');await k.run('cc -Wall qt.c -o qt');k.file('bin/qt',k.get('qt'));
// ほかの言語 (Goose、Ruby) から使うための部品。qtpart は、このパッケージを入れた neo9 で  qt qtpart.cpp  として作り、ext/qtout/ に置く
for(const f of['qtlib.c','qtpart.cpp']){k.file('part/'+f,Q+'part/'+f);k.put(f,Q+'part/'+f);}await k.run('cc -Wall -sub qtlib.c');k.file('bin/qtlib',k.get('qtlib'));k.file('bin/qtpart',k.src('qtout/qtpart'));
for(const f of['MPLUS1p-Regular.ttf','MPLUS1p-Bold.ttf','DejaVuSansMono.ttf','OFL.txt'])k.file('fonts/'+f,k.src('fonts/'+f));for(const f of fs.readdirSync(Q+'samples'))k.file('samples/'+f,Q+'samples/'+f);
for(const f of fs.readdirSync(k.src('qttr')))k.file('translations/'+f,k.src('qttr/'+f));for(const l of['LGPL-3.0-only','GPL-3.0-only','BSD-3-Clause'])k.file('LICENSES/'+l+'.txt',k.src('qtbase/LICENSES/'+l+'.txt'));k.file('LICENSES/Qt-GPL-exception-1.0.txt',k.src('fonts/Qt-GPL-exception-1.0.txt'));k.file('LICENSES/THIRD-PARTY.txt',Q+'LICENSES/THIRD-PARTY.txt');k.file('LICENSES/DejaVu.txt',path.resolve('LICENSES/DejaVu.txt'));k.file('README.md',Q+'README.md');
return{version:'6.8.3-2',title:'Qt (窓のアプリ作りのライブラリー、C++)',license:'LGPL-3.0',home:'https://www.qt.io/',author:'The Qt Company、KDE ほか',needs:['cc'],bin:{qt:'bin/qt',moc:'bin/moc',uic:'bin/uic',rcc:'bin/rcc',qtlib:'bin/qtlib',qtpart:'bin/qtpart'},about:['世界中のパソコンのアプリに使われている、窓・ボタン・メニュー・表・文章の部品です。本物の Qt 6 を neo9 用に組み立てました。','コンパイルは qt 命令 1 つでできます。日本語の書体つき。','Goose と Ruby からも使えます (help qt)。'],
usage:['qt /h0/PKG/qt/samples/hello.cpp','hello','ほかの見本: memo (メモ帳) monitor (neo9 の中を見る)']};};
