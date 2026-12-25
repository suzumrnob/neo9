// neo9 用: データの山がはみ出していないかを確かめる書き方への置きかえと、goose run (組み立てて、そのまま実行する)

// 「S->top = E;」を「S->top = GS_N9TOP(*(S), E);」にする。「+=」も同じ
static string N9Tops(const string &in) {
    string out;
    out.reserve(in.size() + in.size() / 16);
    size_t done = 0;
    auto id = [](char c) { return isalnum((unsigned char)c) || c == '_'; };
    for (size_t at = in.find("->top "); at != string::npos; at = in.find("->top ", at + 6)) {
        auto op = in.compare(at + 6, 2, "= ") == 0 ? 8 : in.compare(at + 6, 3, "+= ") == 0 ? 9 : 0;
        if (!op) continue;
        // 左へ戻って S の始まりを探す
        size_t b = at;
        for (;;) {
            if (b && (in[b - 1] == ')' || in[b - 1] == ']')) {
                int depth = 0;
                do {
                    b--;
                    if (in[b] == ')' || in[b] == ']') depth++;
                    if (in[b] == '(' || in[b] == '[') depth--;
                } while (b && depth);
                continue;
            }
            if (b && id(in[b - 1])) { b--; continue; }
            if (b && in[b - 1] == '.') { b--; continue; }
            if (b > 1 && in[b - 1] == '>' && in[b - 2] == '-') { b -= 2; continue; }
            break;
        }
        if (b && in[b - 1] == '*') continue;      // *(型 *)S->top = … は、先頭の場所そのものは変えない
        size_t e = at + (size_t)op;
        int depth = 0;
        bool comma = false;
        for (; e < in.size() && in[e] != '\n'; e++) {
            if (in[e] == '(' || in[e] == '[' || in[e] == '{') depth++;
            if (in[e] == ')' || in[e] == ']' || in[e] == '}') { if (!depth) break; depth--; }
            if (!depth && in[e] == ';') break;
            if (!depth && in[e] == ',') comma = true;
        }
        if (b < done || b == at || comma || e >= in.size() || (in[e] != ';' && in[e] != ')')) continue;
        auto s = in.substr(b, at - b), v = in.substr(at + (size_t)op, e - at - (size_t)op);
        if (s == "q" && v == "p->top") continue;      // 実行時の部品の中の、道筋の写し (データの山ではない)
        out.append(in, done, b - done);
        out += s + "->top = GS_N9TOP(*(" + s + "), " + (op == 9 ? s + "->top + (" + v + ")" : v) + ")";
        done = e;
        at = e > 6 ? e - 6 : e;
    }
    out.append(in, done, string::npos);
    return out;
}

// 繰り返しの中では、先頭を変数に持ったまま伸ばす: 「uint8_t *t6 = GS(…)->top; … t6 = t5;」。この変数を書きかえる所にも、同じ検査を入れる
static string N9Locals(const string &in) {
    string out;
    out.reserve(in.size() + in.size() / 16);
    size_t done = 0;
    map<string, string> vars;       // 変数の名前 → 山
    for (size_t at = 0; at < in.size();) {
        auto end = in.find('\n', at);
        if (end == string::npos) end = in.size();
        if (in[at] == '}') vars.clear();        // 関数の終わり
        size_t b = at;
        while (b < end && in[b] == ' ') b++;
        bool decl = in.compare(b, 9, "uint8_t *") == 0;
        size_t n = decl ? b + 9 : b, e = n;
        while (e < end && (isalnum((unsigned char)in[e]) || in[e] == '_')) e++;
        if (b > at && e > n && in.compare(e, 3, " = ") == 0 && in[end - 1] == ';') {
            auto name = in.substr(n, e - n), v = in.substr(e + 3, end - 1 - e - 3);
            if (decl) {
                vars.erase(name);
                if (v.compare(0, 3, "GS(") == 0 && v.size() > 6 && v.compare(v.size() - 5, 5, "->top") == 0 && v.find(';') == string::npos) vars[name] = v.substr(0, v.size() - 5);
            } else if (auto it = vars.find(name); it != vars.end() && v.find(';') == string::npos) {
                out.append(in, done, e + 3 - done);
                out += "GS_N9TOP(*(" + it->second + "), " + v + ");";
                done = end;
            }
        }
        at = end + 1;
    }
    out.append(in, done, string::npos);
    return out;
}

int Main(int argc, char **argv);
int Chain(const vector<string> &argv);

// goose new 名前 [種類]: 今いる所に、すぐ動くひな型 名前.goose を作る。もとは /h0/PKG/goose/new/種類.goose
int N9New(int argc, char **argv) {
    const string dir = "/h0/PKG/goose/new/";
    string name = argc > 2 ? argv[2] : "", kind = argc > 3 ? argv[3] : "window";
    if (name.size() > 6 && name.substr(name.size() - 6) == ".goose") name.resize(name.size() - 6);
    auto good = [](const string &s) {
        if (s.empty() || s.size() > 28 || !isalpha((unsigned char)s[0])) return false;
        for (auto c : s) if (!isalnum((unsigned char)c) && c != '_' && c != '-') return false;
        return true;
    };
    if (argc < 3 || argc > 4) {
        fprintf(stderr, "goose new 名前          窓のプログラムのひな型を作る\n"
                        "goose new 名前 text     端末に文字を出すプログラムのひな型を作る\n");
        return 1;
    }
    if (!good(name)) { fprintf(stderr, "goose: 名前は、英字で始めて、英字、数字、- _ で 28 文字まで\n"); return 1; }
    string text;
    if (!good(kind) || !LoadFile(dir + kind + ".goose", text)) {
        fprintf(stderr, "goose: ひな型の種類は window か text です: %s\n", kind.c_str());
        return 1;
    }
    auto file = name + ".goose";
    error_code ec;
    if (filesystem::exists(file, ec)) { fprintf(stderr, "goose: %s は、もうあります (書きかえていません)\n", file.c_str()); return 1; }
    if (filesystem::is_directory(name, ec)) { fprintf(stderr, "goose: %s という名前のディレクトリーがあります。ほかの名前にしてください\n", name.c_str()); return 1; }
    const string mark = "@name@";
    for (size_t at = 0; (at = text.find(mark, at)) != string::npos; at += name.size()) text.replace(at, mark.size(), name);
    auto f = fopen(file.c_str(), "wb");
    bool ok = f && fwrite(text.data(), 1, text.size(), f) == text.size();
    if (f && fclose(f)) ok = false;
    if (!ok) { fprintf(stderr, "goose: %s を書き込めません\n", file.c_str()); return 1; }
    printf("%s を作りました\n  動かす:  goose %s\n  直す:    画面の「ファイル」で開く (/h0/USER にあるものは「プログラム」でも)\n", file.c_str(), file.c_str());
    return 0;
}

// goose x.goose / goose run x.goose [指定] [-- 引数]: 同じ所に実行できるファイルを作り、それに入れ替わる
int N9Run(int argc, char **argv) {
    if (argc > 1 && string(argv[1]) == "new") return N9New(argc, argv);
    vector<string> build = { argv[0], "build" }, args;
    string file;
    bool run = argc > 1 && string(argv[1]) == "run", c = false;
    for (int i = run ? 2 : 1; i < argc; i++) {
        string a = argv[i];
        if (a == "--") { for (i++; i < argc; i++) args.push_back(argv[i]); break; }
        if (a == "-o" || a == "-h" || a == "--help" || a.rfind("--jit", 0) == 0) c = true;
        if (file.empty() && a.size() > 6 && a.substr(a.size() - 6) == ".goose") file = a;
        build.push_back(a);
    }
    if (!run) {     // 命令の名前がなく、ファイルだけのとき
        string a = argc > 1 ? argv[1] : "";
        if (a.empty() || file.empty() || (a[0] != '-' && a != file)) c = true;
    }
    if (c || file.empty()) return Main(argc, argv);
    vector<char *> v;
    for (auto &b : build) v.push_back(b.data());
    v.push_back(nullptr);
    n9quiet = true;
    if (auto code = Main((int)v.size() - 1, v.data())) return code;
    auto exe = file.substr(0, file.size() - 6);
    args.insert(args.begin(), exe.find('/') == string::npos ? "./" + exe : exe);
    Chain(args);
    fprintf(stderr, "goose: cannot run %s\n", exe.c_str());
    return 1;
}

// 部品モジュール (extern "名前") は標準の関数を持たず、呼ぶ側のプログラムから借りる。組み立てるときに
// モジュールの中 (WebAssembly の import) を読み、借りたい名前を、リンカーに取り込ませて外へ出す。
// 組み立てるときにモジュールがまだないと、何を借りるかが分からない。よく使うもの (rt/n9dl.txt の 1 行目) だけを出す。
// 2 行目は、Modula-2 の部品のときに足す。どの指定も、同じものは 1 度だけ
void N9Lend(string name, vector<string> &out) {
    auto add = [&](const string &s) {
        if (out.size() < 400 && std::find(out.begin(), out.end(), s) == out.end()) out.push_back(s);
    };
    auto slurp = [](const string &path, string &s) {
        FILE *f = fopen(path.c_str(), "rb");
        if (!f) return false;
        char b[4096];
        for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) s.append(b, n);
        fclose(f);
        return true;
    };
    auto lang = N9Lang(name);
    if (lang) name = name.substr(8);
    string t, w;
    if (slurp("/h0/PKG/goose/rt/n9dl.txt", t)) {
        int line = 1;
        for (auto c : t) {
            if (c != ' ' && c != '\n') { w += c; continue; }
            if (!w.empty() && (line == 1 || (line == 2 && lang == 2))) add(w);
            w.clear();
            if (c == '\n') line++;
        }
    }
    string m;
    if (!(name.find('/') == string::npos && slurp("/h0/CMDS/" + name, m)) && !slurp(name, m)) return;
    auto p = m.find(string("\0asm", 4));
    if (p == string::npos) return;
    p += 8;
    auto num = [&]() {
        uint64_t v = 0;
        for (int s = 0; p < m.size() && s < 64; s += 7) {
            auto b = (uint8_t)m[p++];
            v |= (uint64_t)(b & 127) << s;
            if (b < 128) break;
        }
        return (size_t)v;
    };
    auto str = [&]() {
        auto n = num();
        if (p > m.size() || n > m.size() - p) { p = m.size(); return string(); }
        auto s = m.substr(p, n);
        p += n;
        return s;
    };
    auto limits = [&]() { auto fl = num(); num(); if (fl & 1) num(); };
    while (p < m.size()) {
        auto id = m[p++];
        auto size = num();
        if (id != 2) {
            if (size > m.size() - p) return;
            p += size;
            continue;
        }
        for (auto n = num(); n > 0 && p < m.size(); n--) {
            auto mod = str(), sym = str();
            if (p >= m.size()) return;
            auto kind = m[p++];
            if (kind == 0) num();
            else if (kind == 1) { p++; limits(); }
            else if (kind == 2) limits();
            else if (kind == 3) p += 2;
            else { p++; num(); }
            auto lent = (mod == "env" && kind == 0) || mod == "GOT.mem" || mod == "GOT.func";
            if (lent && sym.find(',') == string::npos) add("-Wl,--undefined=" + sym + ",--export-if-defined=" + sym);
        }
        return;
    }
}

__attribute__((import_module("os9"), import_name("F$Pkg"))) extern "C" int n9_fetch(const char *name);

// 部品のモジュールの中の、関数の型を読む (F$Call と同じ書き方)。1 度読んだ部品は覚えておく
string N9Sig(string lib, const string &sym) {
    static map<string, map<string, string>> known;
    auto it = known.find(lib);
    if (it == known.end()) {
        auto &out = known[lib];
        it = known.find(lib);
        string m;
        auto slurp = [&](const string &path) {
            FILE *f = fopen(path.c_str(), "rb");
            if (!f) return false;
            char b[4096];
            for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0;) m.append(b, n);
            fclose(f);
            return true;
        };
        auto have = [&]() { return (lib.find('/') == string::npos && slurp("/h0/CMDS/" + lib)) || slurp(lib); };
        if (!have() && !(lib == "SDL2" && n9_fetch("sdl") >= 0 && have())) return "";      // SDL2 は、初めてのときに取り寄せる
        auto p = m.find(string("\0asm", 4));
        if (p == string::npos) return "";
        p += 8;
        auto num = [&]() {
            uint64_t v = 0;
            for (int s = 0; p < m.size() && s < 64; s += 7) {
                auto b = (uint8_t)m[p++];
                v |= (uint64_t)(b & 127) << s;
                if (b < 128) break;
            }
            return (size_t)v;
        };
        auto str = [&]() {
            auto n = num();
            if (p > m.size() || n > m.size() - p) { p = m.size(); return string(); }
            auto s = m.substr(p, n);
            p += n;
            return s;
        };
        auto byte = [&]() { return p < m.size() ? (uint8_t)m[p++] : (uint8_t)0; };
        auto limits = [&]() { auto fl = num(); num(); if (fl & 1) num(); };
        auto type = [&]() { auto c = byte(); return c == 0x7f ? 'i' : c == 0x7e ? 'l' : c == 0x7d ? 'f' : c == 0x7c ? 'd' : '?'; };
        vector<string> types;
        vector<size_t> fns;
        while (p < m.size()) {
            auto id = byte();
            auto size = num();
            if (size > m.size() - p) break;
            auto end = p + size;
            if (id == 1) for (auto n = num(); n && p < end; n--) {
                byte();
                string a;
                for (auto k = num(); k && p < end; k--) a += type();
                char r = 'v';
                for (auto k = num(); k && p < end; k--) r = type();
                types.push_back(r + a);
            }
            if (id == 2) for (auto n = num(); n && p < end; n--) {
                str(); str();
                auto kind = byte();
                if (kind == 0) fns.push_back(num());
                else if (kind == 1) { byte(); limits(); }
                else if (kind == 2) limits();
                else if (kind == 3) p += 2;
                else { byte(); num(); }
            }
            if (id == 3) for (auto n = num(); n && p < end; n--) fns.push_back(num());
            if (id == 7) for (auto n = num(); n && p < end; n--) {
                auto name = str();
                auto kind = byte();
                auto i = num();
                if (!kind && i < fns.size() && fns[i] < types.size()) out[name] = types[fns[i]];
            }
            p = end;
        }
        if (out.count("goose_init")) out.clear();       // Goose の部品は、スライスの渡し方がちがう
    }
    auto f = it->second.find(sym);
    return f == it->second.end() ? "" : f->second;
}
