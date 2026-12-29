// キュー: 卵からかえった竜の子。neo9 が動き出したあとに読むので、起動は待たせない。絵も音も、ここで作る (外の画像や録音は使わない)
const ART=`<svg viewBox="-30 -50 460 440" role="img" aria-label="卵から竜の子キューがかえる">
 <defs>
 <linearGradient id="kyu-body" gradientUnits="userSpaceOnUse" x1="110" y1="80" x2="250" y2="350"><stop offset="0" stop-color="#d3dc7c"/><stop offset=".5" stop-color="#b3c455"/><stop offset="1" stop-color="#8fa63f"/></linearGradient>
 <linearGradient id="kyu-gold" gradientUnits="userSpaceOnUse" x1="80" y1="60" x2="300" y2="350"><stop offset="0" stop-color="#ffe99c"/><stop offset=".45" stop-color="#e5b33a"/><stop offset=".6" stop-color="#f7d978"/><stop offset="1" stop-color="#c78f1c"/></linearGradient></defs>
 <ellipse id="kyu-shadow" cx="200" cy="364" rx="80" ry="10" fill="#d9d3bf"/>
 <clipPath id="kyu-inegg"><path d="M122 0H278V250C280 322 246 362 200 362S120 322 122 250Z"/></clipPath>
 <g id="kyu-in"><g id="kyu-kyu" stroke-linejoin="round" stroke-linecap="round">
  <!-- 羽 -->
  <g id="kyu-wing"><path d="M256 232C282 196 318 192 334 204C322 212 322 222 326 232C312 230 306 238 306 250C292 244 276 252 262 262Z" fill="url(#kyu-gold)" stroke="#4b5727" stroke-width="5"/></g>
  <!-- 背中のとげ -->
  <path d="M262 268l20 10l-22 14zM252 304l17 15l-26 6z" fill="url(#kyu-gold)" stroke="#4b5727" stroke-width="4"/>
  <!-- 足 (ガチョウの水かき) -->
  <path d="M196 340l-22 20q8 4 14 0q6 5 13 0q7 4 13-1l-4-20zM236 330l-10 28q8 5 14 0q7 5 13 0q7 3 12-2l-12-28z" fill="url(#kyu-gold)" stroke="#4b5727" stroke-width="4"/>
  <!-- 9 のたてぼう: 体としっぽ -->
  <path d="M263 160C284 240 262 340 180 346C140 349 104 336 92 300C116 318 140 318 160 308C188 294 192 262 180 232Z" fill="url(#kyu-body)" stroke="#4b5727" stroke-width="6"/>
  <path d="M97 306C78 304 68 288 74 268C92 272 106 284 104 302Z" fill="url(#kyu-gold)" stroke="#4b5727" stroke-width="5"/>
  <path d="M190 238C202 272 194 304 168 318C200 322 226 290 222 238Z" fill="#fbf3d3"/>
  <!-- 9 のまる: 頭 -->
  <g id="kyu-head">
  <path d="M130 106C112 92 106 74 110 58C128 64 144 78 152 96ZM216 96C222 78 238 66 256 62C258 80 252 98 240 112Z" fill="url(#kyu-gold)" stroke="#4b5727" stroke-width="4.5"/>
  <path d="M186 88C236 88 268 122 268 164C268 212 236 242 184 248C136 254 90 242 84 208C80 184 98 172 106 154C110 116 142 88 186 88Z" fill="url(#kyu-body)" stroke="#4b5727" stroke-width="5"/>
  <ellipse cx="132" cy="196" rx="36" ry="22" fill="#fff" opacity=".2"/>
  <g id="kyu-eyes"><ellipse cx="146" cy="153" rx="9" ry="12.5" fill="#2c331a"/><ellipse cx="198" cy="153" rx="9" ry="12.5" fill="#2c331a"/><circle cx="143" cy="148" r="3.6" fill="#fff"/><circle cx="195" cy="148" r="3.6" fill="#fff"/></g>
  <g id="kyu-shut" fill="none" stroke="#2c331a" stroke-width="4.5"><path d="M136 155q10 7 20 0M188 155q10 7 20 0"/></g>
  <path d="M137 132q8-6 16-3M190 129q9-3 16 3" fill="none" stroke="#4b5727" stroke-width="3.5"/>
  <ellipse cx="222" cy="188" rx="12" ry="7" fill="#f08a6c" opacity=".5"/>
  <circle cx="104" cy="194" r="3" fill="#4b5727"/><circle cx="119" cy="190" r="3" fill="#4b5727"/>
  <path id="kyu-smile" d="M140 224q17 8 32-5" fill="none" stroke="#4b5727" stroke-width="4.5"/>
  <path id="kyu-open" d="M138 217q18 5 36-3q0 25-17 26t-19-23z" fill="#c8545a" stroke="#4b5727" stroke-width="4"/>
  </g>
  <!-- 手 -->
  <path d="M184 256q-20-2-26 10M222 254q10 8 4 20" fill="none" stroke="#4b5727" stroke-width="16"/>
  <path d="M184 256q-20-2-26 10M222 254q10 8 4 20" fill="none" stroke="url(#kyu-body)" stroke-width="7"/>
  <g id="kyu-hat"><use href="#kyu-topshape"/></g>
 </g></g>
 <g id="kyu-bottom"><path d="M120 250l20 16l20-18l20 20l20-20l20 18l20-18l20 18l20-16C282 322 246 364 200 364S118 322 120 250Z" fill="#fff8e6" stroke="#8b7a4c" stroke-width="5" stroke-linejoin="round"/>
  <g fill="#e3bf5a"><circle cx="152" cy="306" r="11"/><circle cx="222" cy="332" r="9"/><circle cx="246" cy="292" r="8"/></g></g>
 <g id="kyu-top"><g id="kyu-topshape"><path d="M120 250C120 196 158 146 200 146S280 196 280 250l-20 16l-20-18l-20 18l-20-18l-20 20l-20-20l-20 18Z" fill="#fff8e6" stroke="#8b7a4c" stroke-width="5" stroke-linejoin="round"/>
  <g fill="#e3bf5a"><circle cx="178" cy="190" r="12"/><circle cx="232" cy="212" r="9"/></g></g></g>
 <!-- 割れる前の卵 -->
 <g id="kyu-egg"><path d="M200 146C158 146 120 196 120 250C118 322 154 364 200 364S282 322 280 250C280 196 242 146 200 146Z" fill="#fff8e6" stroke="#8b7a4c" stroke-width="5"/>
  <g fill="#e3bf5a"><circle cx="178" cy="190" r="12"/><circle cx="232" cy="212" r="9"/><circle cx="152" cy="306" r="11"/><circle cx="222" cy="332" r="9"/><circle cx="246" cy="292" r="8"/></g>
  <path id="kyu-crack" d="M120 250l20 16l20-18l20 20l20-20l20 18l20-18l20 18l20-16" fill="none" stroke="#8b7a4c" stroke-width="5" stroke-linejoin="round" pathLength="100" stroke-dasharray="100 100"/></g>
 <g id="kyu-shine" fill="#fff6cf" stroke="#d9a62c" stroke-width="2"><path d="M312 128q3 15 16 18q-13 3-16 18q-3-15-16-18q13-3 16-18z"/><path d="M60 214q2 9 10 11q-8 2-10 11q-2-9-10-11q8-2 10-11z"/></g>
 <g id="kyu-say" transform="translate(-60 -42)"><path d="M44 40q0-22 22-22h66q22 0 22 22v8q0 22-22 22h-6l2 20l-22-20H66q-22 0-22-22z" fill="#fff" stroke="#4b5727" stroke-width="4"/>
  <text id="kyu-word" x="99" y="53" text-anchor="middle" font-size="26" font-weight="700" fill="#4b5727">キュー</text></g>
</svg>`;
const ICON=`<svg aria-hidden="true" viewBox="-3 -1 67 67"><path d="M50 22C54 42 44 57 22 57C15 57 10 54 7 48" fill="none" stroke="#4b5727" stroke-width="15" stroke-linecap="round"/><path d="M50 22C54 42 44 57 22 57C15 57 10 54 7 48" fill="none" stroke="#b3c455" stroke-width="9" stroke-linecap="round"/><path d="M32 4C45 4 53 13 53 25C53 38 44 46 31 47C19 48 8 45 8 36C8 30 11 28 12 23C13 12 21 4 32 4Z" fill="#b3c455" stroke="#4b5727" stroke-width="3"/><path d="M14 15C17 5 25 1 32 1S47 5 50 15l-7 4l-6-5l-6 5l-6-5l-5 5Z" fill="#fff8e6" stroke="#8b7a4c" stroke-width="2.5" stroke-linejoin="round"/><ellipse cx="24" cy="26" rx="3.4" ry="4.5" fill="#2c331a"/><ellipse cx="38" cy="26" rx="3.4" ry="4.5" fill="#2c331a"/><path d="M23 40q5 3 9-1" fill="none" stroke="#4b5727" stroke-width="2.5" stroke-linecap="round"/></svg>`;
const EGG=`<svg aria-hidden="true" viewBox="112 138 176 234"><path d="M200 146C158 146 120 196 120 250C118 322 154 364 200 364S282 322 280 250C280 196 242 146 200 146Z" fill="#fff8e6" stroke="#8b7a4c" stroke-width="9"/><g fill="#e3bf5a"><circle cx="178" cy="190" r="14"/><circle cx="236" cy="216" r="11"/><circle cx="154" cy="300" r="13"/><circle cx="222" cy="326" r="12"/></g></svg>`;

// ---- 絵 (t は、卵がゆれ始めるところからのミリ秒) ----
function actor(root){
const $=i=>root.querySelector('#kyu-'+i),set=(i,t)=>$(i).setAttribute('transform',t),show=(i,b)=>$(i).style.display=b?'':'none';
const cl=x=>Math.max(0,Math.min(1,x)),P=(t,a,b)=>cl((t-a)/(b-a)),E=x=>x*x*(3-2*x),L=(a,b,x)=>a+(b-a)*x;
const HAT=[186,120,-9,.62];
const shell=(x,y,r,s)=>`translate(${x} ${y}) rotate(${r}) scale(${s}) translate(-200 -255)`;
return (t,huhAt=-1e9,cryAt=-1e9)=>{
 const hatched=t>=2700, jump=E(P(t,4200,4850)), peek=E(P(t,2700,3200)), landed=t>=4850;
 // 卵がゆれる
 let w=0;for(const [a,b,k] of [[600,1100,4],[1400,1950,7],[2150,2700,10]])if(t>a&&t<b)w=Math.sin((t-a)/42)*k*Math.sin(Math.PI*P(t,a,b));
 show('egg',!hatched);set('egg',`rotate(${w} 200 364)`);
 $('crack').style.strokeDashoffset=100-100*(P(t,900,1100)*.25+P(t,1700,1900)*.35+P(t,2350,2650)*.4);
 $('crack').style.opacity=t>900?1:0;
 // キュー
 show('kyu',hatched);if(t<4330)$('in').setAttribute('clip-path',`url(#kyu-inegg)`);else $('in').removeAttribute('clip-path');
 let s=L(L(.46,.62,peek),1,jump),dy=-70*Math.sin(Math.PI*jump);
 const sq=landed?Math.exp(-(t-4850)/160)*Math.cos((t-4850)/60)*.12:0, br=landed?Math.sin((t-4850)/480)*.012:0;
 set('kyu',`translate(200 ${358+dy}) scale(${s*(1+sq-br)} ${s*(1-sq+br)}) translate(-200 -358)`);
 // 殻
 show('bottom',hatched&&t<5300);const f=P(t,4250,5300);
 set('bottom',`translate(${-70*E(f)} ${8*f}) rotate(${-28*E(f)} 200 364)`);$('bottom').style.opacity=1-P(t,4800,5300);
 show('top',hatched&&!landed);show('hat',landed);
 const py=L(255,205,peek);
 set('top',shell(L(200,HAT[0],jump),L(py,HAT[1],jump)-80*Math.sin(Math.PI*jump),L(-6*peek,HAT[2],jump),L(1,HAT[3],jump)));
 set('hat',shell(...HAT));
 // 顔
 const h=t-huhAt,huh=h>=0&&h<2600,tilt=huh?E(P(h,0,250))*(1-E(P(h,2300,2600))):0;
 set('head',`rotate(${-13*tilt} 200 235)`);if(tilt)set('hat',`rotate(${-13*tilt} 200 235) `+shell(...HAT));
 const c=(t-3500)%3100,bl=t>3500&&(c<130||(t<4000&&c>250&&c<380));
 show('eyes',!bl);show('shut',bl);
 const cry=!huh&&(t>5100&&t<7000||t-cryAt>=0&&t-cryAt<900);show('open',cry);show('smile',!cry);
 show('shine',landed&&!huh);$('shine').style.opacity=.55+.45*Math.sin(t/330);show('say',cry||huh);$('word').textContent=huh?'キュ?':'キュー';
 set('wing',`rotate(${landed?(t<7000?Math.sin(t/70)*12:Math.sin(t/480)*3):0} 260 250)`);
 $('shadow').setAttribute('rx',(hatched?L(70,86,jump):70)*(1-.3*Math.sin(Math.PI*jump)));
}}
const paint=box=>{box.innerHTML=ART;return actor(box);};

function voice(c,out){
 const noise=c.createBuffer(1,c.sampleRate*.2,c.sampleRate),d=noise.getChannelData(0);for(let i=0;i<d.length;i++)d[i]=Math.random()*2-1;
 const env=(t,v,len)=>{const g=c.createGain();g.gain.setValueAtTime(0,t);g.gain.linearRampToValueAtTime(v,t+.006);g.gain.exponentialRampToValueAtTime(.0008,t+len);g.connect(out);return g};
 const hiss=(t,f,q,v,len)=>{const n=c.createBufferSource(),b=c.createBiquadFilter();n.buffer=noise;b.type='bandpass';b.frequency.value=f;b.Q.value=q;n.connect(b).connect(env(t,v,len));n.start(t);n.stop(t+len)};
 const tone=(t,type,pts,v,len)=>{const x=c.createOscillator();x.type=type;x.frequency.setValueAtTime(pts[0][1],t);for(const [dt,f] of pts.slice(1))x.frequency.exponentialRampToValueAtTime(f,t+dt);x.connect(env(t,v,len));x.start(t);x.stop(t+len);return x};
 const call=(t,pts,hold,len)=>{ // 鳴き声: 「k」の息と、上がる高さ
  hiss(t,2600,1.5,.22,.03);
  for(const [type,m,v] of [['triangle',1,.26],['sine',2,.07],['sine',3,.025]]){
   const x=c.createOscillator(),g=c.createGain(),w=c.createOscillator(),wg=c.createGain(),t1=t+.018;
   x.type=type;x.frequency.setValueAtTime(pts[0][1]*m,t1);for(const [dt,f] of pts.slice(1))x.frequency.exponentialRampToValueAtTime(f*m,t1+dt);
   w.frequency.value=13;wg.gain.setValueAtTime(0,t1);wg.gain.linearRampToValueAtTime(16*m,t1+len);w.connect(wg).connect(x.frequency);
   g.gain.setValueAtTime(0,t1);g.gain.linearRampToValueAtTime(v,t1+.03);g.gain.setValueAtTime(v,t1+hold);g.gain.linearRampToValueAtTime(0,t1+len);
   x.connect(g).connect(out);x.start(t1);w.start(t1);x.stop(t1+len);w.stop(t1+len)}};
 return {
  knock:(t,v)=>{tone(t,'sine',[[0,230],[.07,130]],v,.11);hiss(t,900,2,v*.5,.04)},
  crack:(t,v)=>[0,.028,.05,.09].forEach((k,i)=>hiss(t+k,[3200,2300,4100,2800][i],3,v*[1,.6,.8,.4][i],.035)),
  pop:t=>tone(t,'sine',[[0,260],[.09,720]],.3,.13),
  jump:t=>tone(t,'sine',[[0,300],[.32,900]],.16,.38),
  land:t=>{tone(t,'sine',[[0,190],[.1,90]],.35,.16)},
  shine:t=>[1568,2093,2637].forEach((f,i)=>tone(t+i*.08,'sine',[[0,f]],.05,.6)),
  kyu:t=>call(t,[[0,560],[.13,1180],[.4,1120],[.62,900]],.42,.62),
  huh:t=>call(t,[[0,620],[.1,900],[.26,1500]],.2,.28)}}
// 絵の動きと同じ時刻に鳴らす (秒)
function hatchSound(v,t){
 [.62,.78,.94].forEach(x=>v.knock(t+x,.18));v.crack(t+.92,.3);
 [1.42,1.56,1.70,1.84].forEach(x=>v.knock(t+x,.24));v.crack(t+1.72,.4);
 [2.17,2.29,2.41,2.53].forEach(x=>v.knock(t+x,.3));v.crack(t+2.36,.5);
 v.pop(t+2.7);v.jump(t+4.2);v.land(t+4.85);v.kyu(t+5.12);v.shine(t+5.75)}

let ctx,bus;
// 前の音を止めてから鳴らす。音が使えなくても、絵は動く
function play(f){bus?.disconnect();bus=null;try{ctx??=new AudioContext();ctx.resume();bus=ctx.createGain();bus.gain.value=1.4;bus.connect(ctx.destination);f(voice(ctx,bus),ctx.currentTime+.03);}catch(e){console.warn('音を出せません',e);}}

// ---- 画面の上のキュー: 初めは卵。押すと下に開いてかえる。そのあとは、押したときだけ鳴く ----
const KEY='neo9.kyu',born=()=>{try{return localStorage.getItem(KEY)==='1';}catch{return false;}},still=()=>matchMedia('(prefers-reduced-motion: reduce)').matches;
export function perch(b){
 let box=null;
 const rest=()=>{b.className='kyu';b.innerHTML=ICON+'<span class="say" hidden>キュー</span>';b.title='キュー (押すと鳴きます)';b.setAttribute('aria-label',b.title);b.onclick=cry;b.disabled=false;};
 let quiet;const cry=()=>{play((v,t)=>v.kyu(t));const s=b.querySelector('.say');s.hidden=false;b.classList.remove('hop');void b.offsetWidth;b.classList.add('hop');clearTimeout(quiet);quiet=setTimeout(()=>{s.hidden=true;},900);};
 const hatch=()=>{if(box)return;b.disabled=true;try{localStorage.setItem(KEY,'1');}catch{}
  box=document.createElement('div');box.id='kyu-box';const art=document.createElement('div'),p=document.createElement('p'),x=document.createElement('button');x.textContent='閉じる';x.onpointerdown=e=>e.preventDefault();box.append(art,p,x);b.after(box);box.style.left=Math.max(0,Math.min(b.offsetLeft,b.offsetParent.clientWidth-box.offsetWidth))+'px';
  const draw=paint(art),skip=still()?5100:0,t0=performance.now()-skip;let on=true;play((v,t)=>skip?v.kyu(t):hatchSound(v,t));
  const close=()=>{on=false;box?.remove();box=null;if(b.disabled)rest();};x.onclick=()=>{bus?.disconnect();bus=null;close();};
  const go=()=>{if(!on)return;const t=performance.now()-t0;draw(t);if(t>5100&&!p.textContent){rest();p.textContent='キューが生まれました。これからは、上の小さな絵を押すと鳴きます。';}if(t>11000)return close();requestAnimationFrame(go);};go();};
 b.onpointerdown=e=>e.preventDefault(); // 端末のキー入力を取らない
 if(born())rest();else{b.className='kyu egg';b.innerHTML=EGG+'<small>押してみてください</small>';b.title='卵 (押すとかえります。音が出ます)';b.setAttribute('aria-label',b.title);b.onclick=hatch;}
 b.disabled=false;}
// ---- 動けなかったとき: 首をかしげたキューを、文の上に添える (音は出さない) ----
export function sad(msg){if(!msg.classList.contains('on')||msg.querySelector('.kyu-sad'))return;const d=document.createElement('div');d.className='kyu-sad';paint(d)(9000,8200);msg.prepend(d);}
