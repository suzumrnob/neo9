// 材料: ydp/  YDP Grand Piano の SF2 (https://freepats.zenvoid.org/Piano/acoustic-grand-piano.html)
//       tsf/  TinySoundFont の tsf.h tml.h LICENSE    songs/  Mutopia の曲 (songs/README.md)
//       gm/   MuseScore_General.sf3 (ベースとドラム)   jazz/   stb_vorbis.c (SF3 をほどく道具)
import {execFileSync} from 'node:child_process';import {trio} from './trio.mjs';import os from 'node:os';
export default async(k,fs,path)=>{const D='ydp/YDP-GrandPiano-SF2-20160804/YDP-GrandPiano-20160804',T=fs.mkdtempSync(path.join(os.tmpdir(),'neo9-'))+'/ydp';
console.log(execFileSync(process.execPath,[k.here('sf2flac.mjs'),k.src(D+'.sf2'),T,'12'],{encoding:'utf8'}).trim());
const J=T+'-trio';console.log(await trio(k,k.src('gm/MuseScore_General.sf3'),J+'.sf2'));console.log(execFileSync(process.execPath,[k.here('sf2flac.mjs'),J+'.sf2',J,'12','loop'],{encoding:'utf8'}).trim());
for(const f of['piano.c','engine.h','jazz.h'])k.put(f,k.here(f));for(const f of['tsf.h','tml.h'])k.put(f,k.src('tsf/'+f));await k.run('cc piano.c -pthread -o piano');
k.file('trio.sfh',J+'.sfh');k.file('trio.flac',J+'.flac');for(const e of['.sf2','.sfh','.flac','.raw'])fs.rmSync(J+e);
const JL=fs.readFileSync(k.here('jazz/list.txt'),'utf8').trim().split('\n');for(const f of['list.txt','README.md',...JL])k.file('jazz/'+f,k.here('jazz/'+f));
k.file('piano');for(const f of['piano.c','engine.h','jazz.h'])k.file(f,k.here(f));for(const f of['tsf.h','tml.h'])k.file(f,k.src('tsf/'+f));k.file('ydp.sfh',T+'.sfh');k.file('ydp.flac',T+'.flac');for(const e of['.sfh','.flac','.raw'])fs.rmSync(T+e);
for(const f of['songs.txt','README.md'])k.file('songs/'+f,k.here('songs/'+f));for(const[,f]of fs.readFileSync(k.here('songs/songs.txt'),'utf8').matchAll(/^([\w]+\.mid)\|/gm))k.file('songs/'+f,k.src('songs/'+f));
k.file('LICENSES/ydp.txt',k.src(D+'.txt'));k.file('LICENSES/TinySoundFont.txt',k.src('tsf/LICENSE'));k.file('LICENSES/MuseScore_General.txt',k.here('jazz/LICENSE-MuseScore_General.txt'));
return{version:'0.4',title:'piano (ヤマハのグランドピアノの音で、MIDI の曲とジャズを演奏)',license:'MIT, CC-BY-3.0, CC-BY-SA-3.0, CC-BY-SA-4.0',home:'https://freepats.zenvoid.org/Piano/acoustic-grand-piano.html',author:'neo9、音源は FreePats project と Zenph Studios',bin:{piano:'piano'},
about:['ヤマハの自動演奏ピアノ Disklavier Pro を録音した音源で、MIDI の曲を演奏します。','ジャズは、弾くたびにアドリブが変わるピアノトリオで、12 曲付き (piano -j)。','クラシックは 18 曲付き。/h0/USER に置いた .mid も一覧に出ます。画面の鍵盤はマウスで弾けます。','つないだピアノやキーボード (MIDI) を弾くと、neo9 のピアノの音で鳴ります (「ピアノをつなぐ」)。曲をそのピアノに弾かせることもできます。','強さやペダルのない曲には、自動で表情を付けます (「表情」のボタンで切れます)。'],
usage:['piano                      一覧から選んで演奏','piano -j                   ジャズの一覧から','piano clair.mid            すぐに演奏','piano -w a.wav clair.mid   音のファイルにする','スペース 再生と停止  ←→ 5 秒動かす  ↑↓ 曲を選ぶ  Esc 終わり']};};
