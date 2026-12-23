/* SQLite のファイルの出し入れを neo9 のシステムコールにつなぐ (SQLITE_OS_OTHER)。ロックは、1 つのプロセスで使うものとして省く */
#include "sqlite3.h"
#include <unistd.h>
#include <os9.h>

typedef struct { sqlite3_file b; int fd, del; char name[300]; } F;
#define P(f) ((F *)(f))

static int fclose_(sqlite3_file *f) { I_Close(P(f)->fd); if (P(f)->del) I_Delete(P(f)->name, 0); return SQLITE_OK; }
static int fread_(sqlite3_file *f, void *b, int n, sqlite3_int64 o)
{
    int t = 0, r = 0;
    if (I_Seek(P(f)->fd, o, 0) >= 0) while (t < n && (r = I_Read(P(f)->fd, (char *)b + t, n - t)) > 0) t += r;
    if (t == n) return SQLITE_OK;
    memset((char *)b + t, 0, n - t);
    return r < 0 && r != -E_EOF ? SQLITE_IOERR_READ : SQLITE_IOERR_SHORT_READ;
}
static int fsize_(sqlite3_file *f, sqlite3_int64 *n) { Stat s; if (I_GetStt(P(f)->fd, SS_FD, &s) < 0) return SQLITE_IOERR_FSTAT; *n = s.size; return SQLITE_OK; }
static int fwrite_(sqlite3_file *f, const void *b, int n, sqlite3_int64 o)
{
    sqlite3_int64 z;
    static const char zero[4096];
    fsize_(f, &z);
    for (I_Seek(P(f)->fd, z, 0); z < o;) { int k = o - z > 4096 ? 4096 : o - z; if (I_Write(P(f)->fd, zero, k) < 0) return SQLITE_FULL; z += k; }
    if (I_Seek(P(f)->fd, o, 0) < 0) return SQLITE_IOERR_WRITE;
    return I_Write(P(f)->fd, b, n) == n ? SQLITE_OK : SQLITE_FULL;
}
static int ftrunc_(sqlite3_file *f, sqlite3_int64 n) { return ftruncate(P(f)->fd, n) ? SQLITE_IOERR_TRUNCATE : SQLITE_OK; }
static int fsync_(sqlite3_file *f, int x) { return SQLITE_OK; }
static int lock_(sqlite3_file *f, int x) { return SQLITE_OK; }
static int reserved_(sqlite3_file *f, int *r) { *r = 0; return SQLITE_OK; }
static int ctl_(sqlite3_file *f, int op, void *a) { return SQLITE_NOTFOUND; }
static int sector_(sqlite3_file *f) { return 4096; }
static int chars_(sqlite3_file *f) { return SQLITE_IOCAP_UNDELETABLE_WHEN_OPEN; }
static const sqlite3_io_methods M = {1, fclose_, fread_, fwrite_, ftrunc_, fsync_, fsize_, lock_, lock_, reserved_, ctl_, sector_, chars_};

static int open_(sqlite3_vfs *v, const char *n, sqlite3_file *f, int fl, int *out)
{
    F *p = P(f);
    p->b.pMethods = 0;
    if (n) snprintf(p->name, sizeof p->name, "%s", n);
    else snprintf(p->name, sizeof p->name, "/h0/TMP/sq%d.%u", F_ID(), arc4random());
    p->del = fl & SQLITE_OPEN_DELETEONCLOSE;
    int rw = fl & SQLITE_OPEN_READWRITE ? 3 : 1;
    p->fd = I_Open(p->name, rw);
    if (p->fd < 0 && (fl & SQLITE_OPEN_CREATE)) p->fd = I_Create(p->name, 3, 0x0b);
    if (p->fd < 0) return SQLITE_CANTOPEN;
    p->b.pMethods = &M;
    if (out) *out = fl;
    return SQLITE_OK;
}
static int delete_(sqlite3_vfs *v, const char *n, int d) { int r = I_Delete(n, 0); return r >= 0 ? SQLITE_OK : r == -E_PNNF ? SQLITE_IOERR_DELETE_NOENT : SQLITE_IOERR_DELETE; }
static int access_(sqlite3_vfs *v, const char *n, int f, int *r) { Stat s; *r = I_Stat(n, 1, &s) >= 0; return SQLITE_OK; }
static int full_(sqlite3_vfs *v, const char *n, int m, char *o)
{
    if (*n == '/') { snprintf(o, m, "%s", n); return SQLITE_OK; }
    static Prdsc d;
    F_GPrDsc(F_ID(), &d);
    snprintf(o, m, "%s/%s", d.cwds, n);
    return SQLITE_OK;
}
static int rand_(sqlite3_vfs *v, int n, char *b) { arc4random_buf(b, n); return n; }
static int sleep_(sqlite3_vfs *v, int us) { F_Sleep(us / 1000 + 1); return us; }
static int now64_(sqlite3_vfs *v, sqlite3_int64 *t) { *t = (sqlite3_int64)F_Time() + 210866760000000LL; return SQLITE_OK; }
static int now_(sqlite3_vfs *v, double *t) { sqlite3_int64 i; now64_(v, &i); *t = i / 86400000.0; return SQLITE_OK; }
static int err_(sqlite3_vfs *v, int n, char *b) { return 0; }
static sqlite3_vfs V = {2, sizeof(F), 300, 0, "neo9", 0, open_, delete_, access_, full_, 0, 0, 0, 0, rand_, sleep_, now_, err_, now64_};

int sqlite3_os_init(void) { return sqlite3_vfs_register(&V, 1); }
int sqlite3_os_end(void) { return SQLITE_OK; }
