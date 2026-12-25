// qtlib: Qt を、C++ でない言語から使うための部品。Qt を持つプログラム qtpart を横で始めて、パイプで話す
//   Ruby は require "qt"、Goose は import qt が、これを使う。ほかの言語からも extern で呼べる
//   1 つの頼みごと:  qt_begin("set"); qt_arg("3"); qt_arg("text"); qt_arg("こんにちは"); qt_send();  答えは qt_kind qt_len qt_copy で
#include <os9.h>
typedef struct Ev { struct Ev *next; int n; char b[]; } Ev;
static int out = -1, in = -1, n, cap, kind, len, over;
static char *req, *ans;
static Ev *first, **last = &first;

static void grow(int k) { if (n + k > cap) req = realloc(req, cap = (n + k) * 2 + 256); }
static int all(int p, char *b, int k, int write) { while (k > 0) { int r = write ? I_Write(p, b, k) : I_Read(p, b, k); if (r <= 0) return 0; b += r; k -= r; } return 1; }

// Qt を始める。0 なら成功、負ならエラー番号 (-216 と -221 は、Qt が入っていない)
EXPORT("qt_open") int qt_open(void)
{
    int a[2], b[2], r, s0, s1;
    char id[16];
    if (out >= 0) return 0;
    if ((r = I_Pipe(a)) < 0) return r;
    if ((r = I_Pipe(b)) < 0) return r;
    fflush(stdout);
    // 子は 0 1 2 だけを受け継ぐので、つなぎ替えてから始めて、元に戻す
    s0 = I_Dup(0); I_Close(0); I_Dup(a[0]);
    s1 = I_Dup(1); I_Close(1); I_Dup(b[1]);
    r = F_Fork("qtpart", id, sprintf(id, "%d", F_ID()), 0);
    I_Close(0); I_Dup(s0); I_Close(s0);
    I_Close(1); I_Dup(s1); I_Close(s1);
    I_Close(a[0]); I_Close(b[1]);
    if (r < 0) { I_Close(a[1]); I_Close(b[0]); return r; }
    out = a[1]; in = b[0];
    return 0;
}
EXPORT("qt_begin") void qt_begin(const char *s, int k) { n = 4; grow(k + 1); memcpy(req + n, s, k); n += k; req[n++] = 0; }
EXPORT("qt_arg") void qt_arg(const char *s, int k) { grow(k + 1); memcpy(req + n, s, k); n += k; req[n++] = 0; }

// 1 つ読む: 'r' 返事 'e' できごと 0 終わり
static int get(void)
{
    int k;
    char c;
    if (over || !all(in, (char *)&k, 4, 0) || k < 1 || !all(in, &c, 1, 0)) return over = 1, 0;
    k--;
    if (c == 'e') {
        Ev *e = malloc(sizeof *e + k + 1);
        e->next = 0; e->n = k; e->b[k] = 0;
        if (!all(in, e->b, k, 0)) return over = 1, 0;
        *last = e; last = &e->next;
        return 'e';
    }
    ans = realloc(ans, k + 1);
    if (!all(in, ans, k, 0)) return over = 1, 0;
    ans[k] = 0;
    kind = k ? ans[0] : 'n';
    len = k ? k - 1 : 0;
    return 'r';
}
// 頼んで、返事を待つ。戻り値は答えの種類: n なし b 真偽 i 整数 d 小数 s 文字 o 部品 ! まちがい (説明が文字で入る) 0 Qt が終わっていた
EXPORT("qt_send") int qt_send(void)
{
    int k = n - 4, r;
    if (out < 0 || over) return 0;
    memcpy(req, &k, 4);
    if (!all(out, req, n, 1)) return over = 1, 0;
    while ((r = get()) == 'e') ;
    return r ? kind : 0;
}
// 次のできごとを待つ。1 あり、0 窓が全部閉じた。中身は「部品の番号、0、シグナルの名前、0、種類と値」
EXPORT("qt_next") int qt_next(void)
{
    while (!first) if (!get()) return 0;
    Ev *e = first;
    if (!(first = e->next)) last = &first;
    ans = realloc(ans, e->n + 2);
    ans[0] = 's';
    memcpy(ans + 1, e->b, e->n + 1);
    kind = 's'; len = e->n;
    free(e);
    return atoi(ans + 1) != 0;
}
EXPORT("qt_len") int qt_len(void) { return len; }
EXPORT("qt_copy") void qt_copy(char *p, int k) { memcpy(p, ans + 1, k < len ? k : len); }
EXPORT("qt_int") int qt_int(void) { return ans ? atoi(ans + 1) : 0; }
EXPORT("qt_num") double qt_num(void) { return ans ? atof(ans + 1) : 0; }
