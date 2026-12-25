// ピアノのジャズ (pkg piano) の試験: node test/jazz.test.mjs
import {boot,cmd,ready,sleep} from './h.mjs';
let ok=0,ng=0,win=null,ended=0;const m=boot({cols:160,rows:60});m.ui={open(w){win=w;},ctl(){},paint(w){if(w.o?.length!==w.w*w.h*4)w.o=new Uint8Array(w.w*w.h*4);if(w.grab(w.o))w.n=(w.n||0)+1;},end(){ended++;}};
const A=(n,v,x='')=>{if(v)ok++;else{ng++;console.log('NG:',n,x);}};const T=async(c,want,max=60000)=>{const r=await cmd(m,c,max);A(c,want.test(r),JSON.stringify(r.slice(-600)));return r;};
const until=async(f,ms=20000)=>{const t=Date.now();while(Date.now()-t<ms){if(f())return true;await sleep(20);}return false;};
const wav=()=>{const b=m.get('/h0/USER/a.wav').slice(),x=new Int16Array(b.buffer,44);let pk=0,e=0;for(const v of x){pk=Math.max(pk,Math.abs(v));e+=v*v;}return{x,pk:pk/32768,db:10*Math.log10(e/x.length/2**30)};};
const same=(a,b)=>a.x.length===b.x.length&&a.x.every((v,i)=>v===b.x[i]);const put=(n,t)=>m.put('/h0/USER/'+n,new TextEncoder().encode(t));
await ready(m);await T('chd USER',/^$/);await T('pkg piano',/piano 0\.\d+ を入れました/,90000);
await T('piano -l',/clair\.mid[\s\S]*ladybegood\.lead[\s\S]*embraceable\.lead[\s\S]*jinglebells\.lead/);await T('piano -h',/piano -j[\s\S]*piano -n 番号/);
await T('piano -n 0 -w a.wav ladybegood',/1 からの番号/);
// 同じ番号なら同じ演奏、番号が違えば違う演奏
const go=async(n,f,t=14)=>{await T(`piano -n ${n} -t ${t} -w a.wav ${f}`,new RegExp(` ${t}\\.0 秒`));return wav();};
const a=await go(7,'ladybegood'),b=await go(7,'ladybegood.lead'),c=await go(8,'ladybegood');A('同じ番号は同じ演奏',same(a,b));A('違う番号は違う演奏',!same(a,c));
const all=[...(await cmd(m,'piano -l')).matchAll(/^(\w+)\.lead /gm)].map(x=>x[1]);A('12 曲',all.length===12,all);
for(const f of all)for(const n of f==='embraceable'||f==='ladybegood'?[1,2]:[3]){const q=await go(n,f,30);A(`${f} ${n} の音`,q.pk>.1&&q.pk<=1&&q.db>-36&&q.db<-12,[q.pk,q.db]);}
// 自分の楽譜と、書きまちがい
const bars=Array(8).fill('C  G7 | C5 D5 E5:2').join('\n')+'\n';put('mine.lead','title わたしの曲\ntempo 180\n\n'+bars);await T('piano -l',/mine\.lead\s+.*わたしの曲/);const q=await go(1,'mine.lead',10);A('自分の曲の音',q.pk>.1);
put('x.lead',bars+'H7 | C5:4\n');await T('piano -w a.wav x.lead',/9 行目のコード H7 が読めません。例: G/);put('x.lead',bars+'C | C5:4 z\n');await T('piano -w a.wav x.lead',/9 行目の音 z が読めません。例: D5:2/);put('x.lead',bars+'C G C | C5:4\n');await T('piano -w a.wav x.lead',/9 行目のコードは、1 つ、2 つ、4 つ/);put('x.lead','C | C5:4\n');await T('piano -w a.wav x.lead',/8 小節より短い/);await cmd(m,'del x.lead');
// 窓: ジャズの一覧、別の演奏、ベースとドラム、クラシックへ
m.key(0,'piano -j\r');A('窓',await until(()=>win?.n>3));const R=()=>[...m.rings][0];A('音の輪',await until(()=>R()));const loud=()=>{const r=R();if(!r)return 0;const f=new Float32Array(r.v.buffer,r.v[3],r.v[2]*2);let e=0,o=r.v[5];for(let i=1;i<4000;i++)e=Math.max(e,Math.abs(f[((o-i)&(r.v[2]-1))*2]));return e;};
const click=(x,y)=>{win.push(4,x,y,1);win.push(5,x,y,1);win.push(6,x,y,1);};const px=(x,y)=>{const i=(y*win.w+x)*4;return[...win.o.slice(i,i+3)].join();};
await sleep(300);const on=px(130,55),off=px(16,55);A('ジャズの札が選ばれている',on!==off,[on,off]);A('開くと 1 番の曲が始まる',await until(()=>loud()>.005,8000));click(100,80+34+16);A('一覧から選ぶ',await until(()=>loud()>.005,8000));

// 止めて、曲の同じ場所の音符の並びを見る (番号の字は、この試験では四角になるので比べられない)
const look=async()=>{await until(()=>loud()>.005,8000);click(40,624);await until(()=>loud()<1e-3,9000);click(400,597);await sleep(1500);let h=0;for(let y=70;y<430;y+=3)for(let x=260;x<1030;x+=3){const i=(y*win.w+x)*4;h=(h*31+win.o[i]+win.o[i+2])|0;}return h;};
const h1=await look();click(900,624);await sleep(300);A('別の演奏',await look()!==h1);click(960,624);await sleep(300);A('戻す',await look()===h1);
const b1=px(816,622);click(836,624);A('ドラムを切る',await until(()=>px(816,622)!==b1,3000));click(60,55);A('クラシックへ',await until(()=>px(16,55)===on,3000),px(16,55));A('クラシックの 1 番の曲が始まる',await until(()=>loud()>.005,8000));const c1=await look();A('曲も替わる',c1!==h1);A('一覧の 1 番が選ばれている',px(12,96)!==px(12,96+34));click(180,55);A('ジャズへ戻る',await until(()=>px(130,55)===on,3000));A('ジャズの 1 番の曲が始まる',await until(()=>loud()>.005,8000));A('ジャズの曲に替わる',await look()!==c1);A('ジャズの 1 番が選ばれている',px(12,96)!==px(12,96+34));win.push(1,27,27,0);win.push(2,27,0,0);A('Esc で終わる',await ready(m,0,5000)&&ended>0);
console.log(`${ok} 成功, ${ng} 失敗`);m.stop();process.exit(ng?1:0);