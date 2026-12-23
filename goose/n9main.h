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

// goose x.goose / goose run x.goose [指定] [-- 引数]: 同じ所に実行できるファイルを作り、それに入れ替わる
int N9Run(int argc, char **argv) {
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
