export default(k)=>{const D='fd/freedoom-0.13.0/';k.file('freedoom1.wad',k.src(D+'freedoom1.wad'));for(const f of['COPYING.txt','CREDITS.txt','CREDITS-MUSIC.txt'])k.file(f,k.src(D+f));
return{version:'0.13.0',title:'Freedoom Phase 1 (Doom 用の自由に使えるデータ)',license:'BSD-3-Clause',home:'https://freedoom.github.io/',author:'Freedoom project',about:['Doom のエンジンで遊べる、絵・音・面のデータです。元の Doom のデータは入っていません。']};};
