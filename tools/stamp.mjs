// 公開するファイルの版 (中身から作る番号) を index.html と version.json に書く。GitHub Pages は公開の直後に、古いファイルと新しいファイルを
// 混ぜて配ることがあるので、すべてのファイルを ?v=版 で読み、版が違えば読み直す
import {createHash} from 'node:crypto';import fs from 'node:fs';import path from 'node:path';
const R=path.resolve(import.meta.dirname,'..')+'/',JS=['main','machine','term','win','snd','glops','pc','webr','kyu'],F=[...JS,'proc','gpu','wgpu','wgops','ring','saver','sw'].map(f=>f+'.js').concat('style.css','kernel.wasm','disk.bin','cc/cc.pkg.gz','cc/mt.pkg.gz','cc/sdl.pkg.gz','pkg/index.json');
export const version=()=>{const h=createHash('sha256');for(const f of F)h.update(f).update(fs.readFileSync(R+f));h.update(fs.readFileSync(R+'index.html','utf8').replace(/<!--v-->[^]*?<!--\/v-->/g,''));return h.digest('hex').slice(0,10);};
// 日付は、中身が変わった日 (日本時間)。中身が同じなら、前の日付のまま
const day=v=>{try{const o=JSON.parse(fs.readFileSync(R+'version.json','utf8'));if(o.v===v&&o.d)return o.d;}catch{}return new Date().toLocaleDateString('sv',{timeZone:'Asia/Tokyo'});};
export const stamp=()=>{const v=version(),d=day(v),p=R+'index.html',s=fs.readFileSync(p,'utf8'),B={css:`<link rel="stylesheet" href="style.css?v=${v}">`,js:`<script>globalThis.N9V='${v}';globalThis.N9D='${d}'</script><script type="importmap">${JSON.stringify({imports:Object.fromEntries(JS.map(f=>[`./${f}.js`,`./${f}.js?v=${v}`]))})}</script><script type="module">import './main.js'</script>`};let i=0;fs.writeFileSync(p,s.replace(/<!--v-->[^]*?<!--\/v-->/g,()=>`<!--v-->${i++?B.js:B.css}<!--/v-->`));fs.writeFileSync(R+'version.json',JSON.stringify({v,d})+'\n');return v;};
if(process.argv[1]===import.meta.filename)console.log('version',stamp());
