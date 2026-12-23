// Goose の公式の見本のゲーム。neo9 の goose でコンパイルしておくので、入れるだけで遊べる (先に goose のパッケージを作っておく)
import {execFileSync} from 'node:child_process';
export default async(k,fs)=>{const S=k.src('goose/src/samples/'),P='/h0/PKG/goosegames/';await k.run('pkg goose');
for(const[f,o]of[['30_mini_minecraft','minicraft'],['31_mini_doom','minidoom']]){k.put(f+'.goose',S+f+'.goose');await k.run(`goose build -o ${o} ${f}.goose`);k.file(o);k.file('src/'+f+'.goose',S+f+'.goose');}
k.file('src/data/freedoom1-e1m1.wad',S+'data/freedoom1-e1m1.wad');k.file('LICENSE',k.src('goose/src/LICENSE'));for(const[a,b]of[['fd/freedoom-0.13.0/COPYING.txt','freedoom.txt']])k.file('LICENSES/'+b,k.src(a));for(const f of['SDL3/LICENSE.txt','nuklear/LICENSE','gpk_goose_gfx/LICENSE'])k.file('LICENSES/'+f.split('/')[0]+'.txt',k.src(f));
const d=execFileSync('git',['-C',k.src('goose/src'),'log','-1','--format=%cd','--date=format:%Y.%m.%d'],{encoding:'utf8'}).trim();
return{version:d,title:'ミニ Minecraft とミニ Doom (Goose の公式の見本)',license:'Apache-2.0',home:'https://github.com/aardappel/goose',author:'Wouter van Oortmerssen ほか',needs:[],run:{minicraft:P+'minicraft',minidoom:P+'minidoom --wad '+P+'src/data/freedoom1-e1m1.wad'},about:['新しい言語 Goose の作者が公開している、小さな 3D のゲーム 2 本です。neo9 の goose でコンパイルしました。','ミニ Doom の面と絵と音は Freedoom のものです。ソースは /h0/PKG/goosegames/src にあります。'],
usage:['minicraft   WASD 歩く  マウス 見る  Space 跳ぶ  左 掘る  右 置く  1-8 選ぶ  C 作る  Esc 一時停止','minidoom    WASD 歩く  マウス 向く  左か Ctrl 撃つ  E 扉  Tab 地図  Esc 一時停止']};};
