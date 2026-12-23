# Qt の試験。Chrome の中で動かす: python3 test/qt.test.py   (playwright と Chrome が要る)
import time,subprocess,os,sys
from playwright.sync_api import sync_playwright
R=os.path.dirname(os.path.dirname(os.path.abspath(__file__)));PORT=8138
srv=subprocess.Popen(['python3','-m','http.server',str(PORT),'--bind','127.0.0.1'],cwd=R,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL);time.sleep(1)
ok=ng=0
def A(n,v):
    global ok,ng
    if v: ok+=1
    else: ng+=1;print('NG:',n)
try:
  with sync_playwright() as p:
    b=p.chromium.launch(executable_path=os.environ.get('CHROME','/usr/bin/google-chrome'),args=['--no-sandbox']);g=b.new_context(viewport={'width':1300,'height':800},device_scale_factor=1.25,locale='ja-JP').new_page();E=[]
    g.on('pageerror',lambda e:E.append(str(e)));g.on('console',lambda m:E.append(m.text) if m.type in('error','warning') else 0)
    g.goto(f'http://127.0.0.1:{PORT}/');g.wait_for_function("globalThis.neo9&&neo9.text().includes('$')",timeout=20000)
    txt=lambda:g.evaluate('neo9.text(0,200)');put=lambda n,t:g.evaluate("([n,t])=>neo9.put(n,new TextEncoder().encode(t))",[n,t]);get=lambda n:g.evaluate("n=>{const d=neo9.get(n);return d?new TextDecoder().decode(new Uint8Array(d)):''}",n)
    titles=lambda:g.evaluate("[...document.querySelectorAll('.win:not(.over)')].filter(w=>w.checkVisibility({visibilityProperty:true})).map(w=>w.innerText.trim().split('\\n')[0])")
    def till(f,mx=20):
        t=time.time()
        while time.time()-t<mx:
            if f(): return True
            time.sleep(.05)
        return False
    def prompt():
        r=g.evaluate("(()=>{const o=neo9.term(0);return neo9.line(0,o.y)})()");return r.startswith('neo9:') and r.endswith('$')
    def run(c,mx=120):
        n=len(txt());g.evaluate('t=>neo9.key(0,t)',c+'\r');time.sleep(.3);A(c+' が終わる',till(prompt,mx));return txt()
    go=lambda c:g.evaluate('t=>neo9.key(0,t)',c+'\r');has=lambda s,mx=10:A(s+' ← '+txt()[-160:],till(lambda:s in txt(),mx));press=g.keyboard.press
    title=lambda s,mx=10:A(f'窓 {s}: {titles()}',till(lambda:any(s in t for t in titles()),mx))
    A('pkg qt','入れました' in run('pkg qt'))
    run('makdir /h0/USER/q');put('/h0/USER/q/form.ui',open(R+'/test/qt/form.ui').read());put('/h0/USER/q/main.cpp',open(R+'/test/qt/main.cpp').read());put('/h0/USER/q/hi.txt','from qrc');put('/h0/USER/q/r.qrc','<RCC><qresource prefix="/"><file>hi.txt</file></qresource></RCC>');put('/h0/USER/q/form.pro','TARGET = form\nQT += widgets\nSOURCES += main.cpp\nFORMS += form.ui\nRESOURCES += r.qrc\n')
    run('chd /h0/USER/q');A('qt form.pro','rror' not in run('qt form.pro'))
    go('./form')
    for s in('[qrc from qrc]','[png #ff0000]','[re 34]','[json あ]','[save 保存]','[timer ok]','[dir /h0/CMDS ok]'): has(s)
    title('フォーム');time.sleep(.5);g.keyboard.type('abc');has('[text abc]');press('Control+a');press('Control+c');press('End');press('Control+v');has('[text abcabc]');press('Control+Shift+K');has('[key hit]')
    q=g.locator('.win:not(.over) canvas:visible').last.bounding_box();g.mouse.click(q['x']+80,q['y']+40);A('選ぶ箱が開く',till(lambda:len(titles())==2));press('ArrowDown');press('Enter');has('[box 二]');A('選ぶ箱が閉じる',till(lambda:len(titles())==1))
    g.locator('.win:not(.over) .cap button:visible').last.click();has('[close ok]');has('[end 0]');A('終わる',till(prompt))
    # メモ帳: 開く箱、変換、保存
    run('qt /h0/PKG/qt/samples/memo.cpp');go('memo');title('メモ帳');time.sleep(.5);q=g.locator('.win:not(.over) canvas:visible').last.bounding_box();g.mouse.click(q['x']+200,q['y']+200)
    press('Control+o');title('開く');time.sleep(.5);press('Escape');A('開く箱が閉じる',till(lambda:len(titles())==1))
    g.keyboard.type('Hello ');c=g.context.new_cdp_session(g);c.send('Input.imeSetComposition',{'text':'にほんご','selectionStart':4,'selectionEnd':4});time.sleep(.2);c.send('Input.insertText',{'text':'日本語'});time.sleep(.3)
    press('Control+s');title('保存');time.sleep(.5);press('Enter');title('memo.txt');v=get('/h0/USER/memo.txt');A('保存した中身 '+repr(v),v=='Hello 日本語')
    press('Control+q');A('メモ帳が終わる',till(prompt))
    # モニター: Ctrl+C で止める
    run('qt /h0/PKG/qt/samples/monitor.cpp');go('monitor');title('neo9 モニター');time.sleep(1);g.evaluate('neo9.key(0,String.fromCharCode(3))');A('Ctrl+C で終わる',till(prompt))
    A('端末の注意書き','plugin does not' not in txt() and 'unsupported' not in txt());A(E[:6],not E);b.close()
finally: srv.terminate()
print(f'{ok} 成功, {ng} 失敗');sys.exit(ng>0)
