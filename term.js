// 端末の表示。カーネルのメモリーにある升目をそのまま読んで canvas に描く
import {TW,TH} from './machine.js';
const BG='#12172a',FG='#d5dcf0',SEL='#38508f';
const css=[];const c565=c=>css[c]||(css[c]=c===0xbdf7?FG:`rgb(${(c>>11)*255/31|0} ${(c>>5&63)*255/63|0} ${(c&31)*255/31|0})`);
export class View{
constructor(cv,m){this.cv=cv;this.m=m;this.g=cv.getContext('2d',{alpha:false});this.t=0;this.back=0;this.size=15;this.last='';this.sel=null;}
font(b,i){return`${i?'italic ':''}${b?'600 ':''}${this.size*this.d}px ui-monospace,"SF Mono",Menlo,Consolas,"DejaVu Sans Mono","Noto Sans Mono CJK JP","Hiragino Sans",monospace`;}
// 箱の大きさから桁数と行数を決める
fit(w,h){const d=this.d=Math.min(3,window.devicePixelRatio||1);this.g.font=this.font();this.cw=Math.max(4,Math.round(this.g.measureText('MMMMMMMMMM').width/10));this.ch=Math.round(this.size*d*1.32);this.cols=Math.max(20,Math.min(250,Math.floor(w*d/this.cw)));this.rows=Math.max(4,Math.min(190,Math.floor(h*d/this.ch)));const W=this.cols*this.cw,H=this.rows*this.ch;if(this.cv.width!==W||this.cv.height!==H){this.cv.width=W;this.cv.height=H;}this.cv.style.width=W/d+'px';this.cv.style.height=H/d+'px';this.last='';}
draw(focus){const m=this.m,o=m.term(this.t);if(!o.used)return;const blink=!focus||performance.now()%1100<650;if(this.back>o.lines)this.back=o.lines;const key=[this.t,o.seq,o.x,o.y,blink,focus,this.back,this.sel&&this.sel.join(),o.rows,o.cols].join();if(key===this.last)return;this.last=key;
const g=this.g,{cw,ch}=this,I=m.i32;g.fillStyle=BG;g.fillRect(0,0,this.cv.width,this.cv.height);g.textBaseline='alphabetic';const bl=Math.round(ch*.76);const s=this.norm();
for(let y=0;y<Math.min(o.rows,this.rows);y++){const a=(o.cells+((o.base+y-this.back+TH)%TH)*TW*8)>>2;const by=y*ch;
let run='',rx=0,rc=-1,rf=0;const flush=()=>{if(!run)return;g.font=this.font(rf&1,rf&16);g.globalAlpha=rf&8?.6:1;g.fillStyle=c565(rc);if(run.trim())g.fillText(run,rx*cw,by+bl);if(rf&2)g.fillRect(rx*cw,by+bl+2,run.length*cw,Math.max(1,this.d));g.globalAlpha=1;run='';};
for(let x=0;x<Math.min(o.cols,this.cols);x++){const w=I[a+x*2],at=I[a+x*2+1];let c=w&0x1fffff,fl=w>>>21,fg=at&0xffff,bg=at>>>16;if(c===0xffff)continue;if(fl&4){const q=fg;fg=bg||0x10a5;bg=q;}const wide=x+1<o.cols&&(I[a+x*2+2]&0x1fffff)===0xffff;const ly=y-this.back,insel=s&&(ly>s[1]||ly===s[1]&&x>=s[0])&&(ly<s[3]||ly===s[3]&&x<=s[2]);
if(bg||insel){flush();g.fillStyle=insel?SEL:c565(bg);g.fillRect(x*cw,by,cw*(wide?2:1),ch);}
if(c===32||c===0||c===0xfffe){if(run&&!(fl&2)){flush();}else if(fl&2){if(!run){rx=x;rc=fg;rf=fl;}run+=' ';}continue;}
if(c>=0x2500&&c<0x25a0||c>=0x2800&&c<0x2900){flush();g.fillStyle=c565(fg);if(this.block(c,x*cw,by,cw,ch))continue;}
if(c<127){if(run&&(rc!==fg||rf!==fl))flush();if(!run){rx=x;rc=fg;rf=fl;}run+=String.fromCharCode(c);}else{flush();g.font=this.font(fl&1,fl&16);g.fillStyle=c565(fg);const t=String.fromCodePoint(c),w2=cw*(wide?2:1),mw=g.measureText(t).width;if(mw>w2+1){g.save();g.translate(x*cw,0);g.scale(w2/mw,1);g.fillText(t,0,by+bl);g.restore();}else g.fillText(t,x*cw+(w2-mw)/2,by+bl);}
}flush();}
if(o.curon&&!this.back&&(blink||!focus)){g.fillStyle='#ff7a45';if(focus){g.fillRect(o.x*cw,o.y*ch,cw,ch);const p=(o.cells+((o.base+o.y)%TH)*TW*8>>2)+o.x*2,c=I[p]&0x1fffff;if(c>32&&c<0xfffe){g.fillStyle=BG;g.font=this.font();g.save();g.beginPath();g.rect(o.x*cw,o.y*ch,cw,ch);g.clip();g.fillText(String.fromCodePoint(c),o.x*cw,o.y*ch+bl);g.restore();}}else{g.strokeStyle='#ff7a45';g.lineWidth=this.d;g.strokeRect(o.x*cw+.5,o.y*ch+.5,cw-1,ch-1);}}
if(this.back){g.fillStyle='#ff7a45';const n=o.lines+o.rows,h=Math.max(20,this.cv.height*o.rows/n);g.fillRect(this.cv.width-4*this.d,(o.lines-this.back)/n*this.cv.height,3*this.d,h);}}
// 罫線、四角、点字は字の形に頼らず自分で描く (すき間ができない)
block(c,x,y,w,h){const g=this.g,R=(a,b,p,q)=>{const x0=Math.round(x+a*w),y0=Math.round(y+b*h);g.fillRect(x0,y0,Math.round(x+p*w)-x0,Math.round(y+q*h)-y0);};
if(c>=0x2800){const v=c&255;const r=Math.max(1,Math.min(w/4.6,h/9.2));[[0,0],[0,1],[0,2],[1,0],[1,1],[1,2],[0,3],[1,3]].forEach(([a,b],i)=>{if(v>>i&1){g.beginPath();g.arc(x+w*(.25+a*.5),y+h*(.125+b*.25),r,0,7);g.fill();}});return true;}
if(c>=0x2580){if(c===0x2580)R(0,0,1,.5);else if(c<=0x2588)R(0,1-(c-0x2580)/8,1,1);else if(c<=0x258f)R(0,0,(0x2590-c)/8,1);else if(c===0x2590)R(.5,0,1,1);else if(c<=0x2593){g.globalAlpha=(c-0x2590)/4;R(0,0,1,1);g.globalAlpha=1;}else return false;return true;}
const L={0x2500:'lr',0x2502:'ud',0x250c:'rd',0x2510:'ld',0x2514:'ru',0x2518:'lu',0x251c:'udr',0x2524:'udl',0x252c:'lrd',0x2534:'lru',0x253c:'lrud'}[c];if(!L)return false;const t=Math.max(1,Math.round(this.d*1.2)),mx=Math.round(x+w/2-t/2),my=Math.round(y+h/2-t/2);if(L.includes('l'))g.fillRect(x,my,mx-x+t,t);if(L.includes('r'))g.fillRect(mx,my,x+w-mx,t);if(L.includes('u'))g.fillRect(mx,y,t,my-y+t);if(L.includes('d'))g.fillRect(mx,my,t,y+h-my);return true;}
cell(e){const r=this.cv.getBoundingClientRect();return[Math.max(0,Math.min(this.cols-1,Math.floor((e.clientX-r.left)*this.d/this.cw))),Math.max(0,Math.min(this.rows-1,Math.floor((e.clientY-r.top)*this.d/this.ch)))-this.back];}
norm(){const s=this.sel;if(!s)return null;return s[1]<s[3]||s[1]===s[3]&&s[0]<=s[2]?s:[s[2],s[3],s[0],s[1]];}
copy(){const s=this.norm();if(!s)return'';const o=this.m.term(this.t),r=[];for(let y=s[1];y<=s[3];y++){const a=(o.cells+((o.base+y+TH)%TH)*TW*8)>>2;let l='';for(let x=y===s[1]?s[0]:0;x<=(y===s[3]?s[2]:o.cols-1);x++){const c=this.m.i32[a+x*2]&0x1fffff;if(c!==0xffff&&c!==0xfffe)l+=String.fromCodePoint(c||32);}r.push(l.replace(/ +$/,''));}return r.join('\n');}
}
