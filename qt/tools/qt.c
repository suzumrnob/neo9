// qt: Qt のプログラムを 1 行で作る。  qt app.cpp   qt app.pro   qt main.cpp win.h win.ui icons.qrc -o app
// moc (信号とスロット)、uic (画面の図)、rcc (絵などの埋め込み) を必要なだけ自動で動かし、最後に cc を呼ぶ
#include <os9.h>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#define Q "/h0/PKG/qt"
static char *src[256], *hdr[256], *ui[128], *qrc[64], *opt[128];
static int ns, nh, nu, nq, no, pid, verb, ngen;
static char tmp[64], out[256];
static char *slurp(const char *n) { FILE *f = fopen(n, "r"); if (!f) return 0; fseek(f, 0, 2); long s = ftell(f); rewind(f); char *b = malloc(s + 1); b[fread(b, 1, s, f)] = 0; fclose(f); return b; }
static int exists(const char *n) { struct stat s; return !stat(n, &s); }
static const char *base(const char *p) { const char *b = strrchr(p, '/'); return b ? b + 1 : p; }
static char *stem(const char *p) { char *s = strdup(base(p)), *d = strrchr(s, '.'); if (d) *d = 0; return s; }
static char *beside(const char *p, const char *n) { char *r = malloc(strlen(p) + strlen(n) + 2); int k = base(p) - p; sprintf(r, "%.*s%s", k, p, n); return r; }
static void add(char **l, int *n, int max, const char *s) { for (int i = 0; i < *n; i++) if (!strcmp(l[i], s)) return; if (*n < max) l[(*n)++] = strdup(s); }
static int is(const char *f, const char *e) { const char *d = strrchr(base(f), '.'); return d && !strcasecmp(d + 1, e); }
static void put(const char *f)
{
    if (is(f, "cpp") || is(f, "cc") || is(f, "cxx") || is(f, "c") || is(f, "o") || is(f, "a")) add(src, &ns, 256, f);
    else if (is(f, "h") || is(f, "hpp")) add(hdr, &nh, 256, f);
    else if (is(f, "ui")) add(ui, &nu, 128, f);
    else if (is(f, "qrc")) add(qrc, &nq, 64, f);
    else { fprintf(stderr, "qt: %s: わからない種類のファイルです\n", f); exit(1); }
}
static void clean(void) { if (verb) return; DIR *d = opendir(tmp); struct dirent *e; char n[400]; while (d && (e = readdir(d))) if (e->d_name[0] != '.') { snprintf(n, 400, "%s/%s", tmp, e->d_name); I_Delete(n, 1); } if (d) closedir(d); I_Delete(tmp, 1); }
static void run(const char *cmd, const char *a)
{
    if (verb) fprintf(stderr, "%s %s\n", cmd, a);
    int c = F_Fork(cmd, a, strlen(a), 0), st = 0;
    if (c < 0) die(c, cmd);
    I_SetStt(2, SS_Fg, c);
    while (F_Wait(&st) == -E_Signal);
    if (st) { if (st & 0x200) F_Exit(st); if ((st & 255) >= 100) fprintf(stderr, "%s: ERROR #%d - %s\n", cmd, st & 255, errmsg(st & 255)); clean(); exit(1); }
}
// 簡単な .pro を読む: SOURCES HEADERS FORMS RESOURCES TARGET DEFINES INCLUDEPATH
static void pro(const char *f)
{
    char *b = slurp(f), *p = b;
    if (!b) die(E_PNNF, f);
    char *o = b;                                         // 行の続き (\) と注を片づける
    for (char *s = b; *s;) { if (*s == '#') { while (*s && *s != '\n') s++; continue; } if (*s == '\\' && (s[1] == '\n' || s[1] == '\r')) { s += 2; if (*s == '\n') s++; *o++ = ' '; continue; } *o++ = *s++; }
    *o = 0;
    snprintf(out, sizeof out, "%s", stem(f));
    for (char *l = strtok_r(b, "\n", &p); l; l = strtok_r(0, "\n", &p)) {
        char *e = strchr(l, '='), k[64] = "", *q;
        if (!e || strchr(l, '{') || sscanf(l, " %63[A-Za-z_]", k) != 1) continue;
        for (char *w = strtok_r(e + 1, " \t\r", &q); w; w = strtok_r(0, " \t\r", &q)) {
            char *x = beside(f, w), d[300];
            if (!strcmp(k, "SOURCES") || !strcmp(k, "HEADERS") || !strcmp(k, "FORMS") || !strcmp(k, "RESOURCES")) put(x);
            else if (!strcmp(k, "TARGET")) snprintf(out, sizeof out, "%s", w);
            else if (!strcmp(k, "DEFINES")) { snprintf(d, 300, "-D%s", w); add(opt, &no, 128, d); }
            else if (!strcmp(k, "INCLUDEPATH")) { snprintf(d, 300, "-I%s", w[0] == '/' ? w : x); add(opt, &no, 128, d); }
        }
    }
}
static const char *INC = "-I" Q "/include -I" Q "/include/QtCore -I" Q "/include/QtGui -I" Q "/include/QtWidgets -I" Q "/include/QtXml -DQT_CORE_LIB -DQT_GUI_LIB -DQT_WIDGETS_LIB -DQT_NO_DEBUG";
int main(int ac, char **av)
{
    char a[8000], *b;
    pid = F_ID();
    for (int i = 1; i < ac; i++) {
        if (!strcmp(av[i], "-o") && i + 1 < ac) snprintf(out, sizeof out, "%s", av[++i]);
        else if (!strcmp(av[i], "-v")) verb = 1;
        else if (av[i][0] == '-') add(opt, &no, 128, av[i]);
        else if (is(av[i], "pro")) { char keep[256]; strcpy(keep, out); pro(av[i]); if (*keep) strcpy(out, keep); }
        else put(av[i]);
    }
    if (!ns) { puts("Usage: qt [-o name] [-v] [cc options] file.cpp... [file.h] [file.ui] [file.qrc]\n       qt project.pro"); return 0; }
    if (!*out) snprintf(out, sizeof out, "%s", stem(src[0]));
    snprintf(tmp, sizeof tmp, "/h0/TMP/qt%d", pid);
    I_MakDir("/h0/TMP"); I_MakDir(tmp);
    // となりにある同じ名前の .h と、#include "ui_*.h" の .ui は、書かなくても見つける
    for (int i = 0; i < ns; i++) {
        if (is(src[i], "o") || is(src[i], "a") || !(b = slurp(src[i]))) continue;
        char n[300]; snprintf(n, 300, "%s.h", stem(src[i]));
        char *h = beside(src[i], n); if (exists(h)) add(hdr, &nh, 256, h);
        for (char *p = b; (p = strstr(p, "\"ui_"));) { char u[200]; p += 4; if (sscanf(p, "%190[^.\"]", u) == 1) { strcat(u, ".ui"); h = beside(src[i], u); if (exists(h)) add(ui, &nu, 128, h); } }
        free(b);
    }
    for (int i = 0; i < nu; i++) { snprintf(a, sizeof a, "%s -o %s/ui_%s.h", ui[i], tmp, stem(ui[i])); run("uic", a); }
    int real = ns;
    for (int i = 0; i < nq; i++) { char g[200]; snprintf(g, 200, "%s/qrc_%s.cpp", tmp, stem(qrc[i])); snprintf(a, sizeof a, "-name %s %s -o %s", stem(qrc[i]), qrc[i], g); run("rcc", a); add(src, &ns, 256, g); }
    for (int i = 0; i < nh; i++) {
        b = slurp(hdr[i]); if (!b) die(E_PNNF, hdr[i]);
        if (strstr(b, "Q_OBJECT") || strstr(b, "Q_GADGET") || strstr(b, "Q_NAMESPACE")) { char g[200]; snprintf(g, 200, "%s/moc_%s.cpp", tmp, stem(hdr[i])); snprintf(a, sizeof a, "%s -I%s %s -o %s", INC, tmp, hdr[i], g); run("moc", a); add(src, &ns, 256, g); }
        free(b);
    }
    for (int i = 0; i < real; i++) {
        if (is(src[i], "o") || is(src[i], "a") || !(b = slurp(src[i]))) continue;
        if (strstr(b, "Q_OBJECT")) {
            char m[80]; snprintf(m, 80, "%s.moc", stem(src[i]));
            snprintf(a, sizeof a, "%s -I%s %s -o %s/%s", INC, tmp, src[i], tmp, m); run("moc", a);
            if (!strstr(b, m)) {                          // #include "x.moc" を書き忘れていても動くようにする
                char g[200], cwd[512]; snprintf(g, 200, "%s/%s_all.cpp", tmp, stem(src[i])); FILE *f = fopen(g, "w"); getcwd(cwd, 512);
                fprintf(f, "#include \"%s%s%s\"\n#include \"%s\"\n", src[i][0] == '/' ? "" : cwd, src[i][0] == '/' ? "" : "/", src[i], m); fclose(f); src[i] = strdup(g);
            }
        }
        free(b);
    }
    char *c = malloc(60000); int n = sprintf(c, "-w -std=c++17 %s -I%s -I.", INC, tmp);
    for (int i = 0; i < no; i++) n += sprintf(c + n, " %s", opt[i]);
    for (int i = 0; i < ns; i++) n += sprintf(c + n, " %s", src[i]);
    sprintf(c + n, " -o %s " Q "/lib/n9qt.o -L" Q "/lib -lqneo9 -lqjpeg -lqgif -lqico -lQt6Widgets -lQt6Xml -lQt6Gui -lQt6BundledHarfbuzz -lQt6BundledFreetype -lQt6BundledLibpng -lQt6BundledLibjpeg -lQt6BundledLibjpeg12bits -lQt6BundledLibjpeg16bits -lQt6Core -lQt6BundledZLIB -lQt6BundledPcre2 -lwasi-emulated-signal -lwasi-emulated-mman -lwasi-emulated-getpid -lwasi-emulated-process-clocks", out);
    run("cc", c);
    clean();
    return 0;
}
