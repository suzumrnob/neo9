# Goose の公式の gfx・ui・audio・physics の試験。Chrome の中で動かし、公式の正しい出力と 1 文字ずつ比べる
#   python3 test/goosegfx.test.py Goose のソース [名前の正規表現]     (playwright と Chrome が要る)
import time,subprocess,os,sys,re,base64
GL='webgl2' in sys.argv
if GL: sys.argv.remove('webgl2')
from playwright.sync_api import sync_playwright
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)));PORT=8139;S=os.path.join(os.path.abspath(sys.argv[1]),'test')+'/';PAT=re.compile(sys.argv[2] if len(sys.argv)>2 else '')
srv=subprocess.Popen(['python3','-m','http.server',str(PORT),'--bind','127.0.0.1'],cwd=R,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL);time.sleep(1)
# WebGL2 には計算シェーダーがない。描画方式の名前も 1 つしかない
GPU=[] if GL else ['--enable-unsafe-webgpu','--use-webgpu-adapter=swiftshader','--enable-features=Vulkan','--use-vulkan=swiftshader']
SKIP={'gfx_compute','gfx_compute_views','gfx_copies','gfx_image3d','gfx_indirect','gfx_readback_later','gfx_shader_dialect','gfx_backend'} if GL else {'gfx_image3d','gfx_backend'}  # backend: Vulkan などの名前を調べる試験。image3d: r8 への書き込み (tier1) がソフト描画にない
FIX={'physics_world':lambda s:s.replace('workers 1 and 4','workers 1 and 1')}   # スレッドは 1 つ
ok=ng=0
def A(n,v,x=''):
    global ok,ng
    if v: ok+=1
    else: ng+=1;print('NG:',n,str(x)[:900])
try:
  with sync_playwright() as p:
    b=p.chromium.launch(executable_path=os.environ.get('CHROME','/usr/bin/google-chrome'),args=['--no-sandbox','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist',*GPU]);g=b.new_context(viewport={'width':1440,'height':1000}).new_page();E=[]
    g.on('pageerror',lambda e:E.append(str(e)));g.on('console',lambda m:E.append(m.text) if m.type=='error' else 0)
    g.goto(f'http://127.0.0.1:{PORT}/');g.wait_for_function("globalThis.neo9&&neo9.text().includes('$')",timeout=20000);txt=lambda:g.evaluate('neo9.text(0,100)')
    def wait(mx=60):
        t=time.time();time.sleep(.3)
        while time.time()-t<mx:
            r=g.evaluate("(()=>{const o=neo9.term(0);return neo9.line(0,o.y)})()")
            if r.startswith('neo9:') and r.endswith('$'): return True
            time.sleep(.02)
    def ty(t,w=0):
        g.evaluate("document.querySelectorAll('.win.over .cap button:last-child').forEach(b=>b.click())");g.evaluate('t=>neo9.key(0,t)',t+'\r')
        return wait(w) if w else None
    get=lambda n:(lambda r:base64.b64decode(r) if r else b'')(g.evaluate("n=>{const b=neo9.get(n);if(!b)return'';let s='';for(const c of b)s+=String.fromCharCode(c);return btoa(s)}",n))
    ty('pkg goose',60);ty('chd /h0/USER',5)
    for d in ['test']+['test/'+x for x in('gfx','ui','audio','physics')]:
        g.evaluate("d=>{try{neo9.mkdir('/h0/USER/'+d)}catch{}}",d)
        for f in sorted(os.listdir(S+d[5:])) if '/' in d else []:
            if os.path.isfile(S+d[5:]+'/'+f): g.evaluate("([n,b])=>neo9.put(n,Uint8Array.from(atob(b),c=>c.charCodeAt(0)))",[f'/h0/USER/{d}/{f}',base64.b64encode(open(S+d[5:]+'/'+f,'rb').read()).decode()])
        for f in sorted(os.listdir(S+d[5:])) if '/' in d else []:
            n=f[:-6];x=S+'expected/'+n+'.out'
            if not f.endswith('.goose') or n in SKIP or not PAT.search(n): continue
            if os.path.exists(x):
                ty(f'goose {d}/{f} >out',90);o=get('/h0/USER/out').decode('utf8','replace');e=open(x).read().replace('\r','');e=FIX.get(n,lambda s:s)(e);A(n,o==e,txt()[-300:]+'\n'+'\n'.join(a+' | '+c for a,c in zip(e.split('\n'),o.split('\n')) if a!=c))
            elif '_err_' in n: ty(f'goose {d}/{f} >out',30);A(n,'error: ' in txt()[-900:],txt()[-300:])   # コンパイルで止まるはずのもの
    if not PAT.pattern or PAT.pattern=='samples':
        win=lambda:g.locator('.win:not(.over)').last
        def close(): g.keyboard.press('Escape');time.sleep(1);(win().locator('button').last.click() if g.query_selector('.win:not(.over)') else 0);return wait(10)
        for n,want in(('27_gfx_cube','cube in the middle: true'),('28_physics_boxes','all in the arena: true'),('29_ui_todo','saved ui_todo.png: true')):
            ty(f'goose /h0/PKG/goose/samples/official/{n}.goose');g.wait_for_selector('.win:not(.over)',timeout=90000);time.sleep(4);A(n+' 終わる',close());A(n,want in txt().replace('\n','')[-400:],txt()[-300:])
        A('PNG',get('/h0/USER/gfx_cube.png')[:8]==b'\x89PNG\r\n\x1a\n')
        ty('pkg goosegames',60);ty('minidoom');g.wait_for_selector('.win:not(.over)',timeout=60000);time.sleep(3);c=win().locator('canvas').last;q=c.bounding_box();shot=lambda:g.screenshot(clip=q)
        g.mouse.click(q['x']+300,q['y']+200);time.sleep(1);A('マウスが閉じ込められる',g.evaluate('!!document.pointerLockElement'));v=shot();g.mouse.down();time.sleep(.6);g.mouse.up();g.keyboard.down('w');time.sleep(1);g.keyboard.up('w');A('歩くと絵が変わる',shot()!=v);A('音が進む',g.evaluate("(()=>{const r=[...neo9.rings];return r.length?r[0].v[5]:0})()")>20000);A('minidoom 終わる',close())
        ty('minicraft');g.wait_for_selector('.win:not(.over)',timeout=60000);time.sleep(3);g.keyboard.press('F5');time.sleep(1.5);A('minicraft 終わる',close());A('F5 で保存',len(get('/h0/PKG/goosegames/mini_minecraft.sav'))>1000)
    A('ページの間違い',not E,E[:5]);b.close()
finally: srv.terminate()
print(f'{ok} 成功, {ng} 失敗');sys.exit(1 if ng else 0)
