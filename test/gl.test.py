# 3D の試験。GPU が要るので、Chrome の中で動かす: python3 test/gl.test.py   (playwright と Chrome が要る)
import time,subprocess,os,sys
from playwright.sync_api import sync_playwright
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)));PORT=8137
srv=subprocess.Popen(['python3','-m','http.server',str(PORT),'--bind','127.0.0.1'],cwd=R,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL);time.sleep(1)
ok=ng=0
def A(n,v):
    global ok,ng
    if v: ok+=1
    else: ng+=1;print('NG:',n)
try:
  with sync_playwright() as p:
    b=p.chromium.launch(executable_path=os.environ.get('CHROME','/usr/bin/google-chrome'),args=['--no-sandbox','--use-angle=swiftshader','--enable-unsafe-swiftshader','--ignore-gpu-blocklist']);g=b.new_context(viewport={'width':1300,'height':950}).new_page();E=[]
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
    put('/h0/USER/gltest.c',open(R+'/test/gl/gltest.c').read());r=run('cc -w /h0/USER/gltest.c -lGL -o gltest');A('compile '+r[-800:],'rror' not in r)
    for s in('0','4'):
        key('gltest '+s+'\r');A('gltest '+s+'\n'+last()[-1500:],until(' ng',40) and ' 0 ng' in last());print([l for l in last().split('\n') if l.startswith(('NG','GL '))]);time.sleep(.6)
        c=[shot(20,300),shot(80,80),shot(260,80),shot(470,300)];A(f'重ねた絵 {c}',c[0]==(0,102,0) and c[1]==(255,0,0) and all(abs(a-b)<4 for a,b in zip(c[2],(128,179,128))) and c[3]==(0,0,204));g.keyboard.press('Escape');A('終わり',wait(5))
    # 何度も開いて閉じる (ブラウザーの上限に当たらないこと)、途中で止める
    put('/h0/USER/m.c','#include <GLES3/gl3.h>\n#include <gfx.h>\nint main(int c,char**v){gfx_open("m",80,60);if(gfx_gl(4)<0)return 9;glClearColor(1,0,0,1);for(int i=0;c>1||i<3;i++){glClear(16384);gfx_show();}int p;glReadPixels(1,1,1,1,GL_RGBA,GL_UNSIGNED_BYTE,&p);if(p!=0xff0000ff)return 8;if(c<2)gfx_close();return 0;}');r=run('cc /h0/USER/m.c -lGL -o m');put('/h0/USER/m24','m\n'*24+'echo done24\n');r=run('shell /h0/USER/m24',90);A('24 回 '+r[-300:],'done24' in r and 'ERROR' not in r)
    key('m x\r');time.sleep(1.5);key('\x03');A('Ctrl+C',wait(5));key('m x\r');time.sleep(1.5);g.locator('.win:not(.over) .cap button').nth(1).click();A('×で終わる',wait(6))
    # g3: 形、影、半透明、貼り付け、画面の場所
    put('/h0/USER/t.c','#include <g3.h>\nint main(){g3_open("t",400,300);g3_sky(0x0000ff,0x0000ff);int im=gfx_image(4,4);gfx_target(im);gfx_clear(0x00ff00);gfx_target(0);int f=0;double sx,sy;FILE*o=fopen("t.obj","w");fputs("v -1 -1 0\\nv 1 -1 0\\nv 1 1 0\\nv -1 1 0\\nvn 0 0 1\\nf 1//1 2//1 3//1 4//1\\n",o);fclose(o);int id=g3_load("t.obj");printf("%d %d\\n",id>0,g3_load("nai.obj"));do{g3_camera(0,0,10,0,0,0);g3_shadow(0);g3_glow(1);g3_color(0xff0000);g3_box(-3,0,0,2,2,2);g3_texture(im);g3_color(0xffffff);g3_ball(0,0,0,1);g3_texture(0);g3_push();g3_move(3,0,0);g3_color(0xffff00);g3_draw(id);g3_pop();g3_alpha(128);g3_color(0);g3_box(-3,0,3,.5,.5,.5);g3_alpha(255);sx=g3_screenx(3,0,0);sy=g3_screeny(3,0,0);if(++f==5){printf("at %.0f %.0f\\n",sx,sy);fflush(stdout);}g3_show();}while(gfx_key()!=27);}');r=run('cc /h0/USER/t.c -o t');A('g3 '+r[-300:],'rror' not in r);key('t\r');A('g3 の場所',until('at ',20));l=[x for x in last().split('\n') if x.startswith(('1 -','at '))];A(str(l),l==['1 -216','at 297 150']);time.sleep(1)
    c=[shot(110,150),shot(200,150),shot(297,150),shot(200,20),shot(56,150) if 0 else shot(200,280)];A(f'g3 の絵 {c}',c[0][0]>240 and c[0][1]<20 and c[1][1]>240 and c[1][0]<20 and c[2][0]>240 and c[2][1]>240 and c[2][2]<20 and c[3]==(0,0,255));g.keyboard.press('Escape');wait(5)
    for c,n in(('cc /h0/SAMPLES/scene.c -o s1','s1'),('cc /h0/SAMPLES/boxes.c -o s2','s2 500'),('cc /h0/SAMPLES/shader.c -lSDL2 -lGL -o s3','s3'),('basic09 -o s4 /h0/SAMPLES/BASIC09/planets.b09','s4'),('pascal -o s5 /h0/SAMPLES/PASCAL/dominoes.pas','s5'),('m2 -o s6 /h0/SAMPLES/MODULA2/Knot.mod','s6')):
        r=run(c);A(c+r[-300:],'rror' not in r);key(n+'\r')
        try: g.wait_for_selector('.win:not(.over) canvas.gl',timeout=15000);time.sleep(2.5);A(n+' の絵',len(g.locator('.win:not(.over) .body').last.screenshot())>4000)
        except Exception as x: A(n+str(x)[:100],False)
        g.keyboard.press('Escape');A(n+' の終わり',wait(8));g.evaluate("document.querySelectorAll('.win.over .cap button:last-child').forEach(b=>b.click())")
    A(E[:6],not E);b.close()
finally: srv.terminate()
print(f'{ok} 成功, {ng} 失敗');sys.exit(ng>0)
