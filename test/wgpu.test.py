# WebGPU の試験。Chrome の中で動かす: python3 test/wgpu.test.py   (playwright と Chrome が要る)
import time,subprocess,os,sys
from playwright.sync_api import sync_playwright
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)));PORT=8139
srv=subprocess.Popen(['python3','-m','http.server',str(PORT),'--bind','127.0.0.1'],cwd=R,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL);time.sleep(1)
ok=ng=0
def A(n,v):
    global ok,ng
    if v: ok+=1
    else: ng+=1;print('NG:',n)
try:
  with sync_playwright() as p:
    b=p.chromium.launch(executable_path=os.environ.get('CHROME','/usr/bin/google-chrome'),args=['--no-sandbox','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist','--enable-unsafe-webgpu','--use-webgpu-adapter=swiftshader','--enable-features=Vulkan','--use-vulkan=swiftshader']);g=b.new_context(viewport={'width':1300,'height':950}).new_page();E=[]
    g.on('pageerror',lambda e:E.append(str(e)));g.on('console',lambda m:E.append(m.text) if m.type in('error','warning') else 0)
    g.goto(f'http://127.0.0.1:{PORT}/');g.wait_for_function("globalThis.neo9&&neo9.text().includes('$')",timeout=20000)
    txt=lambda:g.evaluate('neo9.text(0,200)');key=lambda s:g.evaluate('t=>neo9.key(0,t)',s)
    def wait(mx=60):
        t=time.time();time.sleep(.3)
        while time.time()-t<mx:
            r=g.evaluate("(()=>{const o=neo9.term(0);return neo9.line(0,o.y)})()")
            if r.startswith('neo9:') and r.endswith('$'): return True
            time.sleep(.03)
        return False
    def last(): t=txt();return t[t.rfind('neo9:',0,t.rfind('neo9:'))if t.rstrip().endswith('$')else t.rfind('neo9:'):]
    def run(c,mx=60): key(c+'\r');wait(mx);return last()
    def until(s,mx=30):
        t=time.time()
        while time.time()-t<mx:
            if s in last(): return True
            time.sleep(.05)
        return False
    def shot(x,y):
        import io
        from PIL import Image
        im=Image.open(io.BytesIO(g.locator('.win:not(.over) .body').last.screenshot())).convert('RGB');return im.getpixel((x,y))
    put=lambda n,t:g.evaluate("([n,t])=>neo9.put(n,new TextEncoder().encode(t))",[n,t])
    put('/h0/USER/wgtest.c',open(R+'/test/wgpu/wgtest.c').read());r=run('cc -w /h0/USER/wgtest.c -lwebgpu -o wgtest');A('compile '+r[-800:],'rror' not in r)
    r=run('wgtest');A('wgtest\n'+r[-1500:],' 0 ng' in r);A('間違いの文\n'+r[-1500:],'wgpu: ' in r and 'broken' in r)
    run('cc /h0/SAMPLES/particles.c -lwebgpu -o particles');key('particles 100000\r');g.wait_for_selector('.win:not(.over)',timeout=20000);time.sleep(4)
    import io
    from PIL import Image
    im=Image.open(io.BytesIO(g.locator('.win:not(.over) .body').last.screenshot())).convert('RGB').resize((96,60));n=sum(sum(im.getpixel((x,y)))>60 for x in range(96) for y in range(60));A(f'粒 {n}',n>300)
    g.keyboard.press('Escape');A('終わり',wait(5));A('残りなし','wgpu' not in run('mdir'))
    A('ページの間違い '+str(E[:3]),not [x for x in E if 'WebGPU' not in x and 'wgsl' not in x.lower() and 'broken' not in x])
    b.close()
    b=p.chromium.launch(executable_path=os.environ.get('CHROME','/usr/bin/google-chrome'),args=['--no-sandbox','--disable-features=WebGPU','--disable-gpu']);g=b.new_context(viewport={'width':1300,'height':950}).new_page()
    g.goto(f'http://127.0.0.1:{PORT}/');g.wait_for_function("globalThis.neo9&&neo9.text().includes('$')",timeout=20000)
    put('/h0/USER/wgtest.c',open(R+'/test/wgpu/wgtest.c').read());run('cc -w /h0/USER/wgtest.c -lwebgpu -o wgtest');r=run('wgtest');A('WebGPU がないとき\n'+r,'no webgpu' in r);b.close()
finally: srv.terminate()
print(ok,'ok,',ng,'ng');sys.exit(ng>0)
