// Goose と Ruby から、窓、音、SDL、Qt を使う。node test/bind.test.mjs rb | goose   (OpenGL と WebGPU は GPU が要るので、文法とまちがいの知らせだけ)
import {boot,ready,cmd,sleep} from './h.mjs';import fs from 'node:fs';
const what=process.argv[2]||'rb',m=boot({cols:120,rows:60,diskMB:700});let ok=0,ng=0,win=null,notes=0;
const A=(n,c,x)=>{if(c)ok++;else{ng++;console.log('NG',n,'\n',x);}};
m.ui={open(w){win=w;},ctl(){},msg:async()=>1,paint(w){if(w.o?.length!==w.w*w.h*4)w.o=new Uint8Array(w.w*w.h*4);w.grab(w.o);w.n=(w.n||0)+1;},end(){}};
m.onmsg=x=>{if(x.t==='snd'&&x.notes)notes++;};await ready(m);await cmd(m,'chd /h0/USER');const put=(n,s)=>m.put('/h0/USER/'+n,Buffer.from(s)),X=what==='rb'?'mruby':'goose';
A('pkg '+X,/入れました/.test(await cmd(m,'pkg '+X,90000)));
const T=async(c,re,t)=>{const r=(await cmd(m,c,t)).trim();A(c,re.test(r),r);};
const until=async(f,t=8000)=>{for(const e=Date.now()+t;Date.now()<e;){if(f())return true;await sleep(30);}return false;};
const colors=()=>{const u=new Uint32Array(win.o.buffer),s=new Set();for(let i=0;i<u.length;i+=3)s.add(u[i]);return s.size;};
const key=(a,b=a)=>win.push(1,a,b,0),click=(x,y)=>{win.push(5,x,y,1);win.push(6,x,y,1);};
const show=async(f,title,few,act)=>{win=null;const d=X==='mruby'?'packages/mruby/samples/':'goose/samples/';put(f,fs.readFileSync(new URL('../'+d+f,import.meta.url)));m.key(0,X+' '+f+'\r');await until(()=>win?.n>12,40000);A(f+' の窓',win?.n>12&&win.title.startsWith(title),win?.title+' '+m.text().slice(-600));if(!win?.o)return;await until(()=>colors()>=few);A(f+' の絵',colors()>=few,colors());if(act)await act();m.wclose(win);const e=await ready(m,0,8000);A(f+' が終わる',e,m.text().slice(-300));const last=m.text().split('$ '+X+' '+f).at(-1);A(f+' にまちがいや警告がない',!/ERROR #|warning:|trace/.test(last),last);if(!e){m.key(0,'\x03');await ready(m,0,3000);}};
// 端末の上に重ねる見本: 端末がなければ知らせ、あれば自分で終わる
{const f=what==='rb'?'fly_fish.rb':'fly_ufo.goose',c=X+' /h0/PKG/'+X+'/samples/'+f;await T(c,/端末の画面がない/,60000);win=null;m.ui.glass=()=>400|300<<16;m.key(0,c+'\r');await until(()=>win?.n>30,40000);A(f+' の絵',win?.w===400&&win.n>30&&colors()>=4,win&&win.w+' '+win.n+' '+colors());A(f+' が自分で終わる',await ready(m,0,12000),m.text().slice(-300));A(f+' にまちがいがない',!/ERROR #|trace|warning:/.test(m.text().split('$ '+c).at(-1)));delete m.ui.glass;}
if(what==='rb'){
await T('mruby /h0/PKG/mruby/samples/qt_todo.rb',/Qt が入っていません。先に  pkg qt  で入れてください/);
await show('gfx_clock.rb','',4);await show('snd_piano.rb','',3);await show('sdl_blocks.rb','Ruby と SDL2',6);
const R=async(s,re)=>{put('x.rb',s);await T('mruby x.rb',re);};
await R('require "g3"; p Gfx.load("nai.png").class, G3.load("nai.obj").class; G3.open("a",90,90); puts "ok"',/^Integer\nInteger\n(ok|g3: 3D を描けません)/);await R('require "gfx"; Gfx.Line(1,2)',/Line はありません[^]*もしかして line ですか/);await R('require "sdl2"; p SDL::INIT_VIDEO, SDL::Rect.size; SDL.Init(SDL::INIT_VIDEO); p SDL.GetTicks >= 0',/^32\n16\ntrue$/);
await R('require "opengl"; p GL::TRIANGLES, GL::COLOR_BUFFER_BIT; GL.open("a", 64, 64)',/^4\n16384\n[^]*OpenGL \(WebGL2\) が使えません/);
await R('require "webgpu"; p WebGPU::BufferUsage::STORAGE; k=[]; s=WebGPU.struct("BufferDescriptor",{size: 2**33, usage: 3},k); p s.bytesize, s.unpack("L*").include?(3); begin; WebGPU.struct("BufferDescriptor",{sise: 1},k); rescue ArgumentError => e; puts e.message; end; begin; WebGPU.enum("PrimitiveTopology","dots"); rescue ArgumentError => e; puts e.message; end; WebGPU.device',/^128\n\d+\ntrue\n[^\n]*sise はありません\n  あるもの: [^\n]*size[^]*"dots" はありません\n  あるもの: point-list[^]*WebGPU が使えません\n  新しい Chrome か Edge/);
// 途中でメモリーが増えたあとも、部品の関数の名前と文字列を渡せる
await R('require "gfx"; a=[]; 200000.times { |i| a << "x#{i}" }; Gfx.open("題" * 5, 80, 60); p Gfx.width, Gfx.textw("abc") >= 0',/^80\ntrue$/);
}else{
await show('gfx_life.goose','Goose のライフゲーム',5);await show('snd_box.goose','Goose の音',8,async()=>{A('音が出る',await until(()=>notes>2,5000),notes);});await show('sdl_snake.goose','Goose と SDL2',3);
for(const f of['gl_waves','webgpu_galaxy']){put(f+'.goose',fs.readFileSync(new URL('../goose/samples/'+f+'.goose',import.meta.url)));await T('goose build '+f+'.goose',/^built [^\n]*$/,60000);}
put('bad.goose','extern "SDL2" {\n    fn SDL_Init(flags: f64) -> i32;\n}\nfn main() { SDL_Init(1.0); }\n');await T('goose bad.goose',/bad\.goose:2:[^]*部品 SDL2 と合っていません: 1 番目の引数は、宣言では f64/);
put('q.goose','import qt;\nfn main() { qt::make("QLabel", 0); }\n');await T('goose q.goose',/Qt が入っていません。先に  pkg qt  で入れてください/);
}
await T('pkg qt',/入れました/,120000);
if(what==='rb'){
await cmd(m,'del todo.txt');await show('qt_todo.rb','Ruby と Qt',20,async()=>{for(const c of'milk')win.push(3,0,c.charCodeAt(0),0);await sleep(300);key(13);A('Enter で足す',await until(()=>/^- milk$/m.test(Buffer.from(m.get('/h0/USER/todo.txt')||[]).toString()),5000),Buffer.from(m.get('/h0/USER/todo.txt')||[]).toString());click(306,344);A('終わったものを消す',await until(()=>!/^x /m.test(Buffer.from(m.get('/h0/USER/todo.txt')||[]).toString()),5000),Buffer.from(m.get('/h0/USER/todo.txt')||[]).toString());});
const R=async(s,re)=>{put('x.rb','require "qt"\n'+s);await T('mruby x.rb',re);};
await R('w=Qt::Widget.new("a"); w.resize(200,100); p w.width, w.window_title; s=Qt::Slider.new(w, orientation: "Horizontal"); s.set_range(0, 50); s.value = 70; p s.value, s.orientation; n=[]; s.connect(:value_changed) { |v| n << v }; s.value = 3; t=Qt::Timer.new; t.connect(:timeout) { p n; w.close }; w.show; t.start(50); Qt::Application.new.exec; puts "end"',/^200\n"a"\n50\n1\n\[3\]\nend$/);
await R('Qt::Label.new("a").txet = "b"',/QLabel に txet という属性はありません\n  あるもの: [^\n]*text/);await R('Qt::Labl.new("a")',/QLabl という部品はありません/);await R('Qt::PushButton.new("a").connect(:click) {}',/click というシグナルはありません\n  あるもの: [^\n]*clicked/);await R('Qt::Label.new("a", alignment: "Middle")',/alignment に Middle はありません\n  あるもの: [^\n]*AlignLeft/);
}else await show('qt_calc.goose','Goose と Qt',20,async()=>{const pic=()=>Buffer.from(win.o.buffer,0,360*55*4).toString('latin1');const a=pic();for(const[x,y]of[[51,88],[137,88],[309,243],[223,192],[223,243]]){click(x,y);await sleep(250);}A('78 + 3 を押すと、答えのらんが変わる',pic()!==a);});
A('Qt の側も終わる',!/qtpart/.test(await(async()=>{await sleep(1200);return cmd(m,'procs');})()));
console.log(`bind (${what}): ok ${ok}, ng ${ng}`);m.stop();process.exit(ng?1:0);
