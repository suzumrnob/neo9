// 配る部品 (cc/*.pkg.gz) の中に、条件の文書を入れる:  node tools/addlic.mjs   (mkcc.mjs と mksdl.mjs のあとに動かす。何度でもよい)
import fs from 'node:fs';import path from 'node:path';import {gunzipSync,gzipSync} from 'node:zlib';
process.chdir(path.resolve(import.meta.dirname,'..'));
const P={'cc/cc.pkg.gz':['llvm-LICENSE','wasi-libc-LICENSE','wasi-libc-MIT','wasi-libc-musl-COPYRIGHT','yowasp-clang-LICENSE'],'cc/sdl.pkg.gz':['SDL2','SDL_image','SDL_mixer','SDL_ttf','FreeType-FTL','DejaVu']};
for(const[f,L]of Object.entries(P)){const b=gunzipSync(fs.readFileSync(f)),n=b.readUInt32LE(4),h=JSON.parse(b.subarray(8,8+n)),D='LIB/cc/LICENSES',files=h.files.filter(x=>!x.n.startsWith(D)),body=[b.subarray(8+n)];let at=body[0].length;files.push({n:D,a:128|0x3f,s:0,o:at});for(const l of L){const d=fs.readFileSync(`LICENSES/${l}.txt`);files.push({n:`${D}/${l}.txt`,a:0x0b,s:d.length,o:at});body.push(d);at+=d.length;}
if(h.files.some(x=>x.n.startsWith(D))){console.log(f,'もう入っています');continue;}h.files=files;const j=Buffer.from(JSON.stringify(h)),l=Buffer.alloc(8);l.write('N9DK');l.writeUInt32LE(j.length,4);const z=gzipSync(Buffer.concat([l,j,...body]),{level:9});z[9]=255;fs.writeFileSync(f,z);console.log(f,L.length,'文書');}
(await import('./stamp.mjs')).stamp();
