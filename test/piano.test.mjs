// ピアノ (pkg piano) の試験: node test/piano.test.mjs
import {boot,cmd,ready,sleep} from './h.mjs';
let ok=0,ng=0,win=null,ended=0;const m=boot({cols:160,rows:60});m.ui={open(w){win=w;},ctl(){},paint(w){if(w.o?.length!==w.w*w.h*4)w.o=new Uint8Array(w.w*w.h*4);if(w.grab(w.o))w.n=(w.n||0)+1;},end(){ended++;}};
const A=(n,v,x='')=>{if(v)ok++;else{ng++;console.log('NG:',n,x);}};const T=async(c,want,max=90000)=>{const r=await cmd(m,c,max);A(c,want.test(r),JSON.stringify(r.slice(-600)));return r;};
const until=async(f,ms=20000)=>{const t=Date.now();while(Date.now()-t<ms){if(f())return true;await sleep(20);}return false;};
const wav=()=>{const b=m.get('/h0/USER/a.wav').slice(),x=new Int16Array(b.buffer,44);let pk=0,e=0;for(const v of x){pk=Math.max(pk,Math.abs(v));e+=v*v;}return{x,pk:pk/32768,db:10*Math.log10(e/x.length/2**30),s:x.length/88200};};
const hz=(x,w,from=8000)=>{let b=-1,bl=0;for(let L=44100/w*.97;L<44100/w*1.03;L+=.02){const Q=L*4,a=Q|0,f=Q-a;let s=0;for(let i=from;i<from+16000;i++)s+=x[i*2]*(x[(i+a)*2]*(1-f)+x[(i+a+1)*2]*f);if(s>b)b=s,bl=L;}return 44100/bl;};
// 小さな MIDI ファイルを作る。L は [待つ長さ, バイト...] の並び。480 で 0.5 秒
const mid=L=>{const vl=n=>{const r=[n&127];while(n>>=7)r.unshift(n&127|128);return r;},t=[...L.flatMap(([d,...b])=>[...vl(d),...b]),0,255,47,0],n=t.length;return new Uint8Array([...Buffer.from('MThd'),0,0,0,6,0,0,0,1,1,224,...Buffer.from('MTrk'),n>>24,n>>16&255,n>>8&255,n&255,...t]);};
await ready(m);await T('chd USER',/^$/);await T('pkg piano',/piano 0\.\d+ を入れました/);
await T('piano -l',/clair\.mid[\s\S]*月の光[\s\S]*entertainer\.mid/);await T('piano nai',/曲 nai がありません[\s\S]*piano -l/);await T('piano -h',/piano -w/);await T('piano -w a.wav',/曲の名前も要ります/);
m.put('/h0/USER/bad.mid',new TextEncoder().encode('hello, this is not midi'));await T('piano -w a.wav bad.mid',/MIDI ファイル \(\.mid\) として読めません/);await T('piano -s nai.sf2 -w a.wav clair',/音源 nai\.sf2 が読めません/);
// 音の高さ (A=440) と、強さ
for(const[k,w]of[[45,110],[57,220],[69,440],[81,880]]){m.put('/h0/USER/k.mid',mid([[0,0x90,k,90],[1920,0x80,k,0]]));await T('piano -f -t 3 -w a.wav k.mid',/3\.0 秒/);const q=hz(wav().x,w);A(`${w} Hz`,Math.abs(1200*Math.log2(q/w))<8,q);}
const lv=[];for(const v of[30,60,90,120]){m.put('/h0/USER/k.mid',mid([[0,0x90,60,v],[960,0x80,60,0]]));await cmd(m,'piano -f -t 1 -w a.wav k.mid');lv.push(wav().db);}A('強く弾くほど大きい',lv.every((v,i)=>!i||v>lv[i-1]+1.5)&&lv[3]-lv[0]>12,lv);
// ペダルを踏むと、鍵を離しても残る
const tail=async p=>{m.put('/h0/USER/k.mid',mid([...(p?[[0,0xb0,64,127]]:[]),[0,0x90,60,90],[240,0x80,60,0],[1920,0x90,96,1]]));await cmd(m,'piano -f -t 2 -w a.wav k.mid');const{x}=wav();let e=0;for(let i=66150;i<88200;i++)e+=x[i*2]**2;return e;};A('ペダル',await tail(1)>50*await tail(0));
// 表情: 楽譜から作った曲は変わり、強さのある曲は書いてあるとおり
await T('piano -t 20 -w a.wav clair',/20\.0 秒/);const a=wav();A('音が出る',a.pk>.2&&a.pk<=1&&a.db>-32,[a.pk,a.db]);await cmd(m,'piano -f -t 20 -w a.wav clair');const b=wav();A('表情',Math.abs(a.db-b.db)>2,[a.db,b.db]);
for(const l of(await cmd(m,'piano -l')).matchAll(/^(\w+\.mid) .*(?<!USER)$/gm)){await T('piano -t 6 -w a.wav '+l[1],/ 6\.0 秒/);const q=wav();A(l[1]+' の音',q.pk>.08&&q.pk<=1&&q.db>-38,[q.pk,q.db]);}
m.put('/h0/USER/v.mid',mid([[0,0x90,60,40],[240,0x80,60,0],[0,0x90,64,60],[240,0x80,64,0],[0,0x90,67,80],[240,0x80,67,0],[0,0x90,72,100],[240,0x80,72,0]]));await cmd(m,'piano -t 2 -w a.wav v.mid');const c=wav();await cmd(m,'piano -f -t 2 -w a.wav v.mid');const d=wav();A('人の演奏は変えない',c.x.every((v,i)=>v===d.x[i]));
// 音量つまみ (7) で一瞬に変わる強弱は、なだらかにする
{const L=[[0,0xb0,7,50]];for(let i=0;i<48;i++){if(i&&i%8===0)L.push([0,0xb0,7,i%16?120:50]);L.push([0,0x90,60+i%5,70],[240,0x80,60+i%5,0]);}m.put('/h0/USER/c.mid',mid(L));const step=()=>{const{x}=wav();let o=null,b=0;for(let i=0;i<11;i++){let e=0;for(let j=0;j<44100;j++)e+=x[i*88200+j*2]**2;e=10*Math.log10(e+1);if(o!=null)b=Math.max(b,Math.abs(e-o));o=e;}return b;};
await cmd(m,'piano -f -t 12 -w a.wav c.mid');const raw=step();await cmd(m,'piano -t 12 -w a.wav c.mid');const soft=step();A('急な音量をなだらかに',raw>9&&soft<raw*.6,[raw,soft]);}
// テンポの揺れ: 句の終わりでゆるみ、なめらかで、全体の長さは同じ
{const L=[];for(let p=0;p<6;p++)for(let i=0;i<13;i++){const k=72+[0,2,4,5,7,9,7,5,4,2,4,2,0][i],d=i===12?1920:480;L.push([0,0x90,k,70],[d,0x80,k,0]);}m.put('/h0/USER/s.mid',mid(L));m.put('/h0/USER/s.c',new TextEncoder().encode('#include "/h0/PKG/piano/engine.h"\nint main(void){Song*a=song_load("s.mid",1,1,1,0,0),*b=song_load("s.mid",1,1,1,0,1);for(int i=0;i<a->nn;i++)printf("%.1f %.1f\\n",a->n[i].t,b->n[i].t);return 0;}'));
const r=(await cmd(m,'cc s.c -o s; s',60000)).trim().split('\n').map(l=>l.trim().split(' ').map(Number)).filter(x=>x.length===2&&x.every(Number.isFinite)),q=[];for(let i=1;i<60;i++)q.push((r[i][1]-r[i-1][1])/(r[i][0]-r[i-1][0]));A('句の終わりでゆるむ',r.length===78&&[24,37,50].every(i=>q[i]>1.03&&q[i]>q[i-6]+.05),[r.length,q.map(x=>x.toFixed(2)).join()]);A('揺れはなめらか',q.every((x,i)=>x>.85&&x<1.25&&(!i||Math.abs(x-q[i-1])<.14)),q.map(x=>x.toFixed(2)).join());A('全体の長さは同じ',Math.abs(r.at(-1)[1]/r.at(-1)[0]-1)<.02,r.at(-1));}
// 窓: 一覧、再生、止める、ほかの曲、自分の曲、鍵盤
m.key(0,'piano\r');A('窓',await until(()=>win?.n>3));const R=()=>[...m.rings][0];A('音の輪',await until(()=>R()));const loud=()=>{const r=R();if(!r)return 0;const f=new Float32Array(r.v.buffer,r.v[3],r.v[2]*2);let e=0,o=r.v[5];for(let i=1;i<4000;i++)e=Math.max(e,Math.abs(f[((o-i)&(r.v[2]-1))*2]));return e;};
const click=(x,y)=>{win.push(4,x,y,1);win.push(5,x,y,1);win.push(6,x,y,1);};
A('開くと 1 番の曲が始まる',await until(()=>loud()>.01,8000));win.push(1,32,32,0);win.push(2,32,0,0);A('スペースで停止',await until(()=>loud()<2e-3,9000),loud());win.push(1,32,32,0);win.push(2,32,0,0);A('スペースで再生',await until(()=>loud()>.01,5000));const rd=R().v[4];await sleep(500);A('音が進む',R().v[4]-rd>15000,R().v[4]-rd);const lag=R().v[5]-R().v[4];A('遅れが小さい',lag>500&&lag<5000,lag);
click(40,618);A('停止のボタン',await until(()=>loud()<2e-3,9000),loud());click(100,80+34*4+16);A('一覧から選ぶ',await until(()=>loud()>.01,6000));const conf=()=>{const b=m.get('/h0/SYS/piano');return b?Buffer.from(b).toString():'';};click(658,624);A('画面の遅れを覚える',await until(()=>/^lag 100$/m.test(conf()),3000),conf());win.push(1,27,27,0);win.push(2,27,0,0);A('Esc で終わる',await ready(m,0,5000)&&ended>0);
win=null;m.key(0,'piano v.mid\r');await until(()=>win?.n>3);A('自分の曲',await until(()=>loud()>.01,6000));win.push(1,32,32,0);await until(()=>loud()<1e-3,9000);click(543,624);A('次も同じ遅れ',await until(()=>/^wet 30$/m.test(conf())&&/^lag 100$/m.test(conf()),3000),conf());win.push(4,510,570,0);win.push(5,510,570,1);A('鍵盤をマウスで弾く',await until(()=>loud()>.005,3000),loud());win.push(6,510,570,1);m.key(0,'\x03');A('Ctrl+C で終わる',await ready(m,0,5000));A('音の輪を片付ける',await until(()=>!m.rings.size,3000));
console.log(`${ok} 成功, ${ng} 失敗`);m.stop();process.exit(ng?1:0);
