#!/usr/bin/env python3
# neo9 とパソコンの橋 (Mac / Linux 用)。neo9 の pc 命令から頼まれたプログラムを、あなたが許したときだけ動かして、パイプでつなぐ。
#   python3 neo9-pc.py
# 守り: このパソコンの中 (127.0.0.1) からだけ受ける / 公式のページからだけ受ける / 合言葉が要る / プログラムごとに、この窓で許可を取る / シェルは通さない
# 許可と合言葉の置き場所: ~/.neo9-pc.txt (行を消せば、許可を取り消せる)
import base64, collections, hashlib, hmac, os, re, secrets, shutil, signal, socket, struct, subprocess, sys, threading, time
from urllib.parse import quote, unquote

PORT = int(os.environ.get('NEO9_PC_PORT', '9009'))
ORIGINS = ['https://suzumrnob.github.io'] + os.environ.get('NEO9_PC_ORIGIN', '').split()
HOME = os.path.expanduser('~')
CONF = os.environ.get('NEO9_PC_CONF') or os.path.join(HOME, '.neo9-pc.txt')
WINDOW = 1 << 20      # 相手がまだ読んでいないデータを、ここまでしか送らない
MAXMSG = 1 << 21
say_lock, ask_lock, key_lock, conf_lock = threading.Lock(), threading.Lock(), threading.Lock(), threading.Lock()
key, rules = '', set()


def say(s):
    with say_lock:
        print(s, flush=True)


# 画面を書き換える記号などを、見える形にする (許可の窓で、だまされないように)
def show(s):
    return ''.join(c if c.isprintable() else '\\x%02x' % ord(c) if ord(c) < 256 else '\\u%04x' % ord(c) for c in s)


def shown(argv):
    return ' '.join(show(a) if re.fullmatch(r'[\w@%+=:,./\\-]+', a) else '"' + show(a).replace('"', '\\"') + '"' for a in argv)


def load():
    global key
    try:
        with open(CONF, encoding='utf-8') as f:
            for l in f:
                w = l.rstrip('\n').split('\t')
                if w[0] == 'key' and len(w) == 2:
                    key = w[1]
                elif w[0] in ('all', 'just'):
                    rules.add(l.rstrip('\n'))
    except FileNotFoundError:
        pass
    if not re.fullmatch(r'[A-Z2-9]{8}', key):
        key = ''.join(secrets.choice('ABCDEFGHJKLMNPQRSTUVWXYZ23456789') for _ in range(8))
        save()


def save():
    t = CONF + '.new'
    fd = os.open(t, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600)
    with os.fdopen(fd, 'w', encoding='utf-8') as f:
        f.write('key\t' + key + '\n' + ''.join(r + '\n' for r in sorted(rules)))
    os.replace(t, CONF)


def allowed(exe, args, cwd):
    every = 'all\t' + quote(exe, safe='/')
    just = '\t'.join(['just', quote(cwd, safe='/'), quote(exe, safe='/')] + [quote(a, safe='/') for a in args])
    with conf_lock:
        if every in rules or just in rules:
            say('  動かします: ' + shown([exe] + args))
            return True
    with ask_lock:
        with conf_lock:
            if every in rules or just in rules:
                return True
        if sys.stdin.isatty():
            import termios
            termios.tcflush(sys.stdin, termios.TCIFLUSH)      # 前に打ってあったキーで、うっかり許さないように
        say('\n\a■ neo9 が、このプログラムを動かしたいと言っています\n\n    %s\n\n  本体: %s%s\n' % (shown([os.path.basename(exe)] + args), show(exe), '' if cwd == HOME else '\n  場所: ' + show(cwd)))
        say('  y = 今回だけ許す\n  s = まったく同じ頼みは、これからも許す\n  a = このプログラムは、何を頼まれても許す (シェルや Python では、何でもできるようになります)\n  n = 断る')
        try:
            print('  > ', end='', flush=True)
            r = sys.stdin.readline().strip().lower()
        except (EOFError, ValueError):
            r = 'n'
        if r in ('s', 'a'):
            with conf_lock:
                rules.add(every if r == 'a' else just)
                save()
        say('  許しました' if r in ('y', 's', 'a') else '  断りました')
        return r in ('y', 's', 'a')


class Conn:
    def __init__(self, s):
        self.s, self.lock, self.ses, self.buf = s, threading.Lock(), {}, b''

    def need(self, n):
        while len(self.buf) < n:
            d = self.s.recv(65536)
            if not d:
                raise EOFError
            self.buf += d
        r, self.buf = self.buf[:n], self.buf[n:]
        return r

    def raw(self, op, d):
        n = len(d)
        h = bytes([0x80 | op]) + (bytes([n]) if n < 126 else b'\x7e' + struct.pack('>H', n) if n < 65536 else b'\x7f' + struct.pack('>Q', n))
        with self.lock:
            self.s.sendall(h + d)

    def send(self, t, i, d=b''):
        try:
            self.raw(2, bytes([t]) + struct.pack('<I', i) + d)
        except OSError:
            pass

    # 1 つのまとまりを読む (種類, 中身)
    def msg(self):
        kind, out = 0, b''
        while True:
            a, b = self.need(2)
            op, n = a & 15, b & 127
            if not b & 128 or a & 0x70:
                raise EOFError
            if n == 126:
                n, = struct.unpack('>H', self.need(2))
            elif n == 127:
                n, = struct.unpack('>Q', self.need(8))
            if n + len(out) > MAXMSG:
                raise EOFError
            m, d = self.need(4), self.need(n)
            if n:
                k = (m * (n // 4 + 1))[:n]
                d = (int.from_bytes(d, 'big') ^ int.from_bytes(k, 'big')).to_bytes(n, 'big')
            if op == 8:
                raise EOFError
            if op == 9:
                self.raw(10, d)
            elif op in (0, 1, 2):
                kind, out = op or kind, out + d
                if a & 128:
                    return kind, out

    def hello(self):
        self.s.settimeout(10)
        h = b''
        while b'\r\n\r\n' not in h:
            d = self.s.recv(4096)
            if not d or len(h) > 16384:
                raise EOFError
            h += d
        h, self.buf = h.split(b'\r\n\r\n', 1)
        ls = h.decode('latin1').split('\r\n')
        H = {k.strip().lower(): v.strip() for k, _, v in (l.partition(':') for l in ls[1:])}
        ok = ls[0].startswith('GET ') and H.get('upgrade', '').lower() == 'websocket' and H.get('host') in ('127.0.0.1:%d' % PORT, 'localhost:%d' % PORT) and H.get('origin') in ORIGINS and 'sec-websocket-key' in H
        if not ok:
            self.s.sendall(b'HTTP/1.1 403 Forbidden\r\nContent-Length: 0\r\nConnection: close\r\n\r\n')
            raise EOFError
        acc = base64.b64encode(hashlib.sha1((H['sec-websocket-key'] + '258EAFA5-E914-47DA-95CA-C5AB0DC85B11').encode()).digest())
        self.s.sendall(b'HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: ' + acc + b'\r\n\r\n')
        k, d = self.msg()
        w = d.decode('utf-8', 'replace').split(' ')
        good = k == 1 and len(w) == 3 and w[:2] == ['neo9', '1'] and hmac.compare_digest(w[2].encode(), key.encode())
        if not good:
            with key_lock:      # 当てずっぽうを、1 秒に 1 回までにする
                time.sleep(1)
            self.raw(1, b'key')
            say('合言葉の違う頼みを断りました')
            raise EOFError
        self.raw(1, b'ok 1 ' + (b'Mac' if sys.platform == 'darwin' else b'Linux'))
        self.s.settimeout(None)

    def run(self):
        try:
            self.hello()
            say('neo9 とつながりました')
            try:
                while True:
                    k, d = self.msg()
                    if k == 2 and len(d) >= 5:
                        self.take(d[0], struct.unpack('<I', d[1:5])[0], d[5:])
            finally:
                say('neo9 と切れました')
        except (EOFError, OSError):
            pass
        finally:
            for x in list(self.ses.values()):
                x.gone()
            self.s.close()

    def take(self, t, i, d):
        if t in (1, 6):
            if i not in self.ses and len(self.ses) < 64:
                x = self.ses[i] = Session(self, i)
                threading.Thread(target=x.start, args=(d, t == 6), daemon=True).start()
            return
        x = self.ses.get(i)
        if not x:
            return
        if t == 2:
            x.put(d)
        elif t == 3:
            x.put(None)
        elif t == 4:
            x.kill()
        elif t == 5 and len(d) == 4:
            with x.cv:
                x.credit += struct.unpack('<I', d)[0]
                x.cv.notify_all()


class Session:
    def __init__(self, c, i):
        self.c, self.i, self.p, self.dead = c, i, None, False
        self.cv, self.credit, self.inq, self.last, self.stuck = threading.Condition(), WINDOW, collections.deque(), 0, 0

    def fail(self, s):
        self.c.ses.pop(self.i, None)
        self.c.send(6, self.i, s.encode())

    def start(self, d, ask):
        w = d.decode('utf-8', 'replace').split('\0')
        if len(w) < 2 or not w[1]:
            return self.fail('頼み方が違います')
        cwd, cmd, args = os.path.abspath(os.path.join(HOME, os.path.expanduser(w[0]))), os.path.expanduser(w[1]), w[2:]
        if not os.path.isdir(cwd):
            return self.fail(w[0] + ': パソコンに、そのフォルダーがありません')
        path = os.pathsep.join(p for p in os.environ.get('PATH', os.defpath).split(os.pathsep) if os.path.isabs(p))
        exe = shutil.which(cmd if os.path.isabs(cmd) else os.path.join(cwd, cmd) if '/' in cmd else cmd, path=path)
        if not exe:
            return self.fail(w[1] + ': パソコンに、そのプログラムがありません')
        if ask:
            self.c.ses.pop(self.i, None)
            for t, b in ((1, b''), (2, ('文字のプログラム。パイプでつながります\n  %s\n' % exe).encode()), (4, bytes(4))):
                self.c.send(t, self.i, b)
            return
        self.c.send(7, self.i)      # 許可を待っている
        if not allowed(exe, args, cwd):
            return self.fail('パソコンの側で断られました')
        if self.dead:
            return
        try:
            self.p = subprocess.Popen([exe] + args, cwd=cwd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, bufsize=0, start_new_session=True)
        except OSError as e:
            return self.fail('%s: 動かせません (%s)' % (w[1], e.strerror))
        self.c.send(1, self.i)
        ts = [threading.Thread(target=self.pump, args=a, daemon=True) for a in ((2, self.p.stdout), (3, self.p.stderr))]
        for t in ts + [threading.Thread(target=self.feed, daemon=True)]:
            t.start()
        st = self.p.wait()
        self.last = time.time()
        # 終わったあとも、残りの出力を送り切る。裏に残った子がパイプを持っていても、1 秒静かなら終わりにする
        while any(t.is_alive() for t in ts) and (self.stuck or time.time() - self.last < 1) and not self.dead:
            for t in ts:
                t.join(.02)
        self.put(None)
        self.c.ses.pop(self.i, None)
        self.c.send(4, self.i, struct.pack('<i', st if st >= 0 else 128 - st))

    def pump(self, t, f):
        try:
            while True:
                d = os.read(f.fileno(), 65536)
                if not d:
                    break
                with self.cv:
                    self.stuck += 1
                    while self.credit <= 0 and not self.dead:
                        self.cv.wait()
                    self.stuck -= 1
                    self.credit -= len(d)
                if self.dead:
                    break
                self.last = time.time()
                self.c.send(t, self.i, d)
        except OSError:
            pass
        f.close()

    def put(self, d):
        with self.cv:
            self.inq.append(d)
            self.cv.notify_all()

    def feed(self):
        f, ok = self.p.stdin, True
        while True:
            with self.cv:
                while not self.inq:
                    self.cv.wait()
                d = self.inq.popleft()
            if d is None:
                break
            v = memoryview(d)
            while ok and v:
                try:
                    v = v[os.write(f.fileno(), v):]
                except OSError:
                    ok = False      # 相手がもう読まない
            self.c.send(5 if ok else 8, self.i, struct.pack('<I', len(d)))
        try:
            f.close()
        except OSError:
            pass

    # Ctrl+C: 子もまとめて止める
    def kill(self):
        self.dead = True
        with self.cv:
            self.cv.notify_all()
        if self.p and self.p.poll() is None:
            for s in (signal.SIGTERM, signal.SIGKILL):
                try:
                    os.killpg(self.p.pid, s)
                except OSError:
                    return
                for _ in range(20):
                    if self.p.poll() is not None:
                        return
                    time.sleep(.05)

    # ページが閉じた: パイプだけ切る (書きかけのあるアプリを、勝手に閉じない)
    def gone(self):
        self.dead = True
        self.put(None)


def main():
    if os.name == 'nt':
        sys.exit('Windows では、PowerShell の窓に次の 1 行を貼り付けてください:\n  irm https://suzumrnob.github.io/neo9/pc/windows.txt | iex')
    load()
    l = socket.socket()
    l.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    try:
        l.bind(('127.0.0.1', PORT))
    except OSError:
        sys.exit('%d 番が使われています。もう動いていませんか?' % PORT)
    l.listen(8)
    say('neo9 とパソコンの橋を動かしています。止めるには Ctrl+C\n\n  neo9 で、最初に 1 回だけ:   pc -k %s-%s\n\n許可の記録: %s (今 %d 件。行を消せば取り消せます)' % (key[:4], key[4:], CONF, len(rules)))
    signal.signal(signal.SIGINT, lambda *a: os._exit(0))
    while True:
        s, _ = l.accept()
        s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        threading.Thread(target=Conn(s).run, daemon=True).start()


main()
