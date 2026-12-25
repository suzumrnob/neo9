// Goose のソースへの小さな変更。上流が変わって当たらなくなったら、止まって知らせる
import fs from 'node:fs';import {execFileSync} from 'node:child_process';
const [W,SRC]=process.argv.slice(2),ed=(f,a,b)=>{const p=W+'/'+f,s=fs.readFileSync(p,'utf8');if(!s.includes(a))throw new Error(`${f}: 変更する所が見つかりません: ${a}`);fs.writeFileSync(p,s.replace(a,()=>b));};
// 版は git から。zip で取ったソースのときは、環境変数 GOOSE_REV に「番号 日付」を入れる
const ver=process.env.GOOSE_REV||execFileSync('git',['-C',SRC,'log','-1','--format=%h %cs'],{encoding:'utf8'}).trim();
fs.writeFileSync(W+'/goose_version.h',`#define GOOSE_VERSION "neo9 (${ver})"\n`);
fs.writeFileSync(W+'/build_paths.h','#pragma once\n#define GOOSE_STDLIB_PATH "/h0/PKG/goose/stdlib"\n');
// 公式の部品 (gfx など) は、パッケージに組み立て済みで入れてある。無いものは、入れ方を知らせる
const P='/h0/PKG/goose/pkg/',pk=(process.env.GOOSE_PKGS||'').split(' ').filter(Boolean);
fs.writeFileSync(W+'/builtin_packages.h',`#pragma once\nnamespace goose {\ninline const BuiltinPackage builtin_packages[] = {\n${pk.map(n=>`    { "${n}", nullptr, "${P}${n}/", "${P}${n}" },\n`).join('')}    { nullptr, nullptr, nullptr, nullptr },\n};\ninline const char blessed_table[] = R"GSBT(${fs.readFileSync(W+'/blessed.txt','utf8')})GSBT";\n}\n`);
// 32 ビットでは size_t と uint64_t が別の型になる
// ポインターは 4 バイト (元は 8 バイトの世界だけを考えている)。型は詰めて並べられる (#pragma pack(1)) ので、スライス = 4+8、伸びる配列への参照 = 4+4
ed('codegen_types.h','return IsResz(t->ref->sub) ? 16 : 8;','return IsResz(t->ref->sub) ? 8 : 4;');ed('codegen_types.h','case TY_SLICE: return 16;','case TY_SLICE: return 12;');
ed('codegen_types.h',': IntSize((IntStorage)t->ref->lenstorage))\n                            : 8;\n        case TY_SLICE: return 8;',': IntSize((IntStorage)t->ref->lenstorage))\n                            : 4;\n        case TY_SLICE: return 4;');
ed('typecheck_exprs.h','min(exitat + 1, stmts.size())','min<size_t>(exitat + 1, stmts.size())');
// ----- 作ったプログラムの側 -----
// データの山 (data stack) は、仮想メモリーの予約の代わりに、メモリーを分けて使う。山の数で割った大きさ (多くて 256 MB)
const R='runtime_inline.h';
ed(R,'typedef struct {\n    uint8_t *top;\n} gs_stack;','typedef struct {\n    uint8_t *top;\n    uint8_t *lim;   /* neo9 */\n} gs_stack;\n#define GS_N9TOP(s, v) (__extension__({ gs_stack *n9s = &(s); uint8_t *n9v = (v); if (n9v > n9s->lim) gs_stack_overflow(n9v); n9v; }))');
ed(R,'    gs_regions[i].committed = p;','    gs_regions[i].committed = p;\n    stack->lim = p + usable;   /* neo9 */');
// 仕事をするスレッド (thread_fn) があるときは、main に 384 MB、スレッドに合わせて 256 MB。1 つの山は 4 MB より小さくしないで、代わりに hardware_threads() の答えを減らす。その数を超えて同時に動くスレッドの山は 1 MB
ed(R,'    reserve -= reserve % gs_region_page;',`    {   /* neo9 */
        #ifdef _REENTRANT
            /* スレッドを作る前に伸ばしておく (わけは lib/mt.c) */
            for (size_t n = (size_t)896 << 20; n >= (size_t)64 << 20; n /= 2) {
                void *all = malloc(n);
                __asm__ volatile("" : "+r"(all));   /* 消されないように */
                if (all) { free(all); break; }
            }
        #endif
        uint64_t n9 = ((workerregions > 0 ? 384ull : 928ull) << 20) / (uint64_t)(mainregions > 0 ? mainregions : 1);
        n9 = n9 > gap + (1ull << 20) ? n9 - gap : 1ull << 20;
        if (n9 > (256ull << 20)) n9 = 256ull << 20;
        if (reserve > n9) reserve = n9;
        if (workerregions > 0) {
            uint64_t w = (uint64_t)workerregions, all = 256ull << 20, c = (uint64_t)n9_cores(), most = all / (w * (gap + (4ull << 20)));
            if (c > most) c = most;
            if (c < 1) c = 1;
            uint64_t z = all / (w * c);
            z = z > gap + (1ull << 20) ? z - gap : 1ull << 20;
            if (z > reserve) z = reserve;
            gs_n9w = (size_t)(z - z % gs_region_page);
            gs_n9cap = (int64_t)c;
        }
    }
    reserve -= reserve % gs_region_page;`);
ed(R,'static size_t gs_region_usable, gs_region_gap, gs_region_reserve, gs_region_page;','static size_t gs_region_usable, gs_region_gap, gs_region_reserve, gs_region_page;\nstatic size_t gs_n9w;       /* neo9: スレッドの山 1 つの大きさ */\nstatic int64_t gs_n9cap;    /* neo9: スレッドの数の目安 */\nstatic int64_t gs_n9live;   /* neo9: 今動いているスレッドの数 */\nstatic GS_TLS int64_t gs_n9rank;   /* neo9: 自分が始まったとき、何本目だったか */');
ed(R,'    size_t usable = gs_region_limit(gs_region_reserve);\n    uint8_t *p;','    size_t usable = gs_region_limit(gs_region_reserve);\n    if (gs_current_thread_id >= 0 && gs_n9w) {   /* neo9 */\n        size_t n9 = gs_n9rank <= gs_n9cap ? gs_n9w : GS_REGION_MIN;\n        if (usable > n9) usable = n9;\n    }\n    uint8_t *p;');
ed(R,'    if (r->usable < gs_region_reserve) {','    if (r->usable < gs_region_reserve && gs_current_thread_id < 0) {');
ed(R,'        gs_thread_cap = spare > workerregions ? spare / workerregions : 1;','        gs_thread_cap = spare > workerregions ? spare / workerregions : 1;\n        if (gs_n9cap && gs_n9cap < gs_thread_cap) gs_thread_cap = gs_n9cap;   /* neo9 */');
ed(R,'    gs_regions_begin(gs_workerregions);','    gs_n9rank = __atomic_add_fetch(&gs_n9live, 1, __ATOMIC_SEQ_CST);   /* neo9 */\n    gs_regions_begin(gs_workerregions);');ed(R,'    free(t->args);\n    gs_release_regions();','    free(t->args);\n    gs_release_regions();\n    __atomic_sub_fetch(&gs_n9live, 1, __ATOMIC_SEQ_CST);   /* neo9 */');
// neo9 で一度に動けるスレッドは 56 本まで。いっぱいのときは、どれかが終わるのを待ってから作る。3 秒のあいだ 1 本も終わらなければ、あきらめる
ed(R,'            if (!failed) failed = pthread_create(&handle, &attr, gs_thread_main, t);',`            if (!failed) failed = pthread_create(&handle, &attr, gs_thread_main, t);
            for (int64_t tries = 0, was = -1; failed == EAGAIN && tries < 300; tries++) {   /* neo9 */
                int64_t now = 0;
                for (gs_thread *o = gs_threads; o; o = o->next) now++;
                if (now != was) tries = 0, was = now;
                struct timespec at;
                clock_gettime(CLOCK_REALTIME, &at);
                if ((at.tv_nsec += 10000000) >= 1000000000) at.tv_nsec -= 1000000000, at.tv_sec++;
                pthread_cond_timedwait(&gs_threads_done, &gs_threads_mutex, &at);
                failed = pthread_create(&handle, &attr, gs_thread_main, t);
            }`);
// 山の先頭を書き戻すたびに、はみ出していないかを確かめる (保護ページの代わり)
ed('main.cpp','    return out;\n        };\n        if (!outfile.empty() && !nocgen) {','    return N9Locals(N9Tops(out));\n        };\n        if (!outfile.empty() && !nocgen) {');
ed('main.cpp','\nint Main(int argc, char **argv) {','\n#include "n9main.h"\n\nint Main(int argc, char **argv) {');
fs.copyFileSync(new URL('n9main.h',import.meta.url),W+'/n9main.h');
ed('main.cpp','    return goose::Main(argc, argv);\n}','    return goose::N9Run(argc, argv);\n}');
// C コンパイラーに渡す引数。スレッドか par for を使うプログラムにだけ -pthread を付け、実行時の部品も別に作る
// import x from "持ち主/リポジトリー@版"; は、git の代わりに pkg fetch で取り寄せる
ed('packages.h','auto git = FindOnPath("git");','string git = "git";');
ed('packages.h','            if (update) {\n                RunGit(git, { "-C", dir, "fetch"','            if (false) {\n                RunGit(git, { "-C", dir, "fetch"');
ed('packages.h','                    if (IsCommitHash(s.ref)) {\n                        RunGit(git, { "init"','                    if (true) {\n                        auto r = RunProcess({ "/h0/CMDS/pkg", "fetch", cat(s.url, "@", s.ref), tmp });\n                        if (!r.started || r.code) throw CompileError { r.output };\n                    } else if (IsCommitHash(s.ref)) {\n                        RunGit(git, { "init"');
ed('packages.h','                ec = RenamePath(tmp, dir);','                if (update) RemoveTree(dir);\n                ec = RenamePath(tmp, dir);');
ed('build.h','            f = { "-O2" };\n        }','            f = { "-O2" };\n        }\n        for (auto x : { "-w", "-I/h0/PKG/goose/rt", "-include", "/h0/PKG/goose/rt/neo9_rt.h" }) f.push_back(x);\n        if (opts.mt) f.push_back("-pthread");');
ed('build.h',"the program's C is built for\n","the program's C is built for\n    bool mt = false;          // neo9: スレッドを使う\n");
ed('build.h','b.opts.debug ? "debug" : "release");','b.opts.debug ? "debug" : "release", b.opts.mt ? "-mt" : "");');
ed('main.cpp','        if (jit && !nocgen) {\n            // TinyCC','        buildopts.mt = cg.usesthreads || cg.usespar;\n        if (jit && !nocgen) {\n            // TinyCC');
ed('build.h','    if (!opts.dryrun) fprintf(msgs, "built','    if (!opts.dryrun && !n9quiet) fprintf(msgs, "built');ed('build.h','namespace goose {','namespace goose {\ninline bool n9quiet = false;');
ed('build.h','vector<string> libs = { "-lm", "-pthread" };','vector<string> libs = { "/h0/PKG/goose/rt/n9gfx.o", "-lwasi-emulated-signal", "-lwasi-emulated-process-clocks", "-lwasi-emulated-getpid", "-Wl,-z,stack-size=8388608" };');
ed(R,'#if (GS_NEED_THREADS || GS_NEED_PAR) && !defined(__TINYC__)','#if (GS_NEED_THREADS || GS_NEED_PAR) && !defined(__TINYC__) && (!defined(__wasi__) || defined(_REENTRANT))');
// コンパイル用のスレッドは作らず、そのまま動く
ed('main.cpp','pthread_create(&th, &attr, CompilerThreadMain, &t);','1;');ed('main.cpp','pthread_join(th, nullptr);','');
ed('main.cpp','extern "C" void gs_raise_main_stack(void);','');ed('main.cpp','    gs_raise_main_stack();','');
// ----- シェーダー ----- SPIR-V などの代わりに、WebGL2 用の GLSL ES 3.00 と WebGPU 用の WGSL を、1 つの文にして MSL の欄に入れる。
// 前の「//種類と番号 名前」の行は、goose/gfx/n9sdl3_gpu.c が結びつけに使う。WGSL は、命令 spv2wgsl (tools/spv2wgsl) が SPIR-V から作る。片方に直せないものは、もう片方だけで動く
const SH=(a,b)=>ed('shaderc.c',a,b);
SH('static unsigned char *write_blob(',`char *n9_wgsl(const void *spv, size_t size);
static const char *n9_src; static CSPV_Stage n9_st; static CSPV_Options n9_op;
static char *n9_both(const CSPV_Result *r) {
    const CSPV_Reflection *rf = &r->reflection;
    char *s = shaderc_printf("//neo9\\n"), *t;
    for (int i = 0; i < (int)asize(rf->uniform_blocks); i++, free(t)) { t = s; s = shaderc_printf("%s//u%d %s\\n", t, rf->uniform_blocks[i].binding, rf->uniform_blocks[i].name); }
    for (int i = 0; i < (int)asize(rf->samplers); i++, free(t)) { t = s; s = shaderc_printf("%s//s%d %s\\n", t, rf->samplers[i].binding, rf->samplers[i].name); }
    char *w = n9_wgsl(r->spirv, (size_t)r->word_count * 4), *g = NULL;
    if (n9_st != CSPV_STAGE_COMPUTE) { CSPV_Options o = n9_op; o.emit_glsl300 = true; CSPV_Result q = cspv_compile_ex(n9_src, n9_st, &o); if (q.success && q.glsl300) g = shaderc_strdup(q.glsl300); cspv_free(&q); }
    t = s; s = shaderc_printf("%s%s\\n//WGSL\\n%s", t, g ? g : "", w ? w : ""); free(t); free(w); free(g);
    return s;
}

static unsigned char *write_blob(`);
SH('size_t msl_len = strlen(r->msl), hlsl_len = strlen(r->hlsl);','char *n9g = n9_both(r); const char *n9h = ""; size_t msl_len = strlen(n9g), hlsl_len = 0;');
SH('h.spirv_size = (uint32_t)(r->word_count * 4);','h.spirv_size = 0;');SH('    memcpy(blob + h.spirv_offset, r->spirv, h.spirv_size);\n','');SH('r->msl, msl_len);','n9g, msl_len); free(n9g);');SH('r->hlsl, hlsl_len','n9h, hlsl_len');
SH('    CSPV_Result r = cspv_compile_ex(source, cs, &opts);','    n9_src = source; n9_st = cs; n9_op = opts;\n    CSPV_Result r = cspv_compile_ex(source, cs, &opts);');
// ----- モジュールをつなぐ ----- extern "名前" { ... } は、公式では共有ライブラリーを開く。neo9 では F$Link でつなぐ (goose/rt/dlfcn.h)。
// 言語ごとの渡し方に合わせる。スライスは、C には (場所, 個数)、Modula-2 には (場所, HIGH)、BASIC09 にはどの引数も (場所, バイト数) で渡す
ed(R,'static int gs_dl_spelling(const gs_dllib *lib, char *buf) {\n','static int gs_dl_spelling(const gs_dllib *lib, char *buf) {\n#ifdef __wasi__   /* neo9 */\n    int n9 = snprintf(buf, GS_OS_PATH_MAX, "%s", lib->name);\n    if (n9 >= 0) return n9 > 0 && n9 < GS_OS_PATH_MAX ? n9 : 0;\n#endif\n');
ed('ast.h','namespace goose {','namespace goose {\n// neo9: extern "basic09:..." は 1、"modula2:..." は 2、ほかは 0\ninline int N9Lang(const std::string &lib) { return lib.rfind("basic09:", 0) == 0 ? 1 : lib.rfind("modula2:", 0) == 0 ? 2 : 0; }\n// 部品の関数の本当の型。1 文字目は答え (v はなし)、あとは引数: i 32 ビット l 64 ビット f float d double。分からなければ空 (n9main.h)\nstd::string N9Sig(std::string lib, const std::string &sym);');
ed('typecheck_calls.h','    if (sf->rets.size() > 1)\n        Error(sf->line, cat("extern fn ", sf->name, " returns at most one value"));',`    if (auto n9 = N9Lang(sf->dylib)) {      // neo9
        for (auto pt : spec->argtypes) {
            auto t = ast.BorrowedOf(pt);
            if (t->kind == TY_REF && t->ref->sub->kind == TY_ARRAY && t->ref->sub->arr->akind == A_GROW)
                Error(sf->line, cat("extern fn ", sf->name, ": a growing array cannot cross to ", n9 == 1 ? "BASIC09" : "Modula-2", ": pass a slice"));
        }
        if (n9 == 1 && !sf->rets.empty())
            Error(sf->line, cat("extern fn ", sf->name, ": a BASIC09 procedure returns no value: take the result through a reference, r: f64&"));
    }
    if (sf->rets.size() > 1)
        Error(sf->line, cat("extern fn ", sf->name, " returns at most one value"));`);
ed('codegen_calls.h','    if (dynamic) Append(s, " (*", DlSlot(sp), ")(");\n',String.raw`    if (dynamic) {      // neo9
        auto lang = N9Lang(sp->sf->dylib);
        string types, nparams, nargs;
        auto real = lang ? string() : N9Sig(sp->sf->dylib, sp->sf->cname);
        size_t at = 1;
        auto kind = [](const string &t) {
            if (t == "gs_f64") return 'd';
            if (t == "gs_f32") return 'f';
            if (t == "gs_i64" || t == "gs_u64") return 'l';
            if (t.rfind("gs_i", 0) == 0 || t.rfind("gs_u", 0) == 0 || t.rfind("r_", 0) == 0) return 'i';      // r_ は参照 (ポインター)
            if (t == "double") return 'd';
            if (t == "float") return 'f';
            if (t == "int64_t" || t == "uint64_t") return 'l';
            if (t == "void") return 'v';
            if (t == "bool" || t == "gs_bool" || t.find("int") != string::npos || t.find('*') != string::npos) return 'i';
            return '?';
        };
        auto say = [](char c) { return c == 'i' ? "i32 かポインター" : c == 'l' ? "i64" : c == 'f' ? "f32" : c == 'd' ? "f64" : "なし"; };
        auto wrong = [&](const string &why) {
            Fail(sp->sf->line, cat("extern fn ", sp->sf->name, ": 宣言が部品 ", sp->sf->dylib, " と合っていません: ", why));
        };
        // 64 ビットと書いてあっても、部品が 32 ビットなら (ポインター)、32 ビットで渡す
        auto fit = [&](string t) {
            if (real.empty() || kind(ret) == '?') return t;
            if (at < real.size()) {
                auto k = kind(t), r = real[at];
                if (k == 'l' && r == 'i') t = "uint32_t";
                else if (k != '?' && r != '?' && k != r) wrong(cat(at, " 番目の引数は、宣言では ", say(k), "、部品では ", say(r)));
            }
            at++;
            return t;
        };
        auto pass = [&](string t, const string &a) {
            t = fit(t);
            Append(types, types.empty() ? "" : ", ", t);
            Append(nargs, nargs.empty() ? "" : ", ", a);
        };
        for (size_t i = 0; i < sp->argtypes.size(); i++) {
            auto t = ast.BorrowedOf(sp->argtypes[i]);
            auto a = cat("a", i);
            Append(nparams, i ? ", " : "", CT(sp->argtypes[i]), " ", a);
            if (t->kind == TY_SLICE) {
                pass("void *", cat("(void *)", a, ".data"));
                pass("int32_t", lang == 1 ? cat("(int32_t)(", a, ".len * (int64_t)sizeof(*", a, ".data))")
                                : lang == 2 ? cat("(", a, ".len > 0 ? (int32_t)(", a, ".len - 1) : (gs_panic(\"an empty slice cannot cross to Modula-2\"), 0))")
                                            : cat("(int32_t)", a, ".len"));
            } else if (lang == 1) {
                auto ref = t->kind == TY_REF;
                pass("void *", cat(ref ? "(void *)" : "(void *)&", a));
                pass("int32_t", cat("(int32_t)sizeof(", ref ? "*" : "", a, ")"));
            } else {
                pass(CT(sp->argtypes[i]), a);
            }
        }
        // BASIC09 と、値を返さない Modula-2 の手続きは、C では int を返す
        auto slot = lang && sp->rets.empty() ? string("int32_t") : ret;
        if (!real.empty() && kind(ret) != '?') {
            if (at != real.size()) wrong(cat("引数は、宣言では ", at - 1, " 個、部品では ", real.size() - 1, " 個 ([:] は、場所と個数の 2 個に数えます)"));
            auto k = kind(ret), r = real[0];
            if (k == 'l' && r == 'i') slot = "uint32_t";
            else if (k == 'v' && r != 'v') slot = r == 'd' ? "double" : r == 'f' ? "float" : r == 'l' ? "int64_t" : "int32_t";
            else if (k != r && r != '?') wrong(cat("答えは、宣言では ", say(k), "、部品では ", say(r)));
        }
        return cat(s, slot, " (*", DlSlot(sp), ")(", types.empty() ? "void" : types, ");\nstatic GS_DL_CALL ", ret, " ", DlCall(sp),
                   "(", nparams.empty() ? "void" : nparams, ") { ", sp->rets.empty() ? "" : "return ", DlSlot(sp), "(", nargs, "); }\n");
    }
    s += ret;
    if (dynamic) Append(s, " (*", DlSlot(sp), ")(");
`);ed('codegen_calls.h','string s = dynamic ? DataLinkage() : "";\n    s += ret;','string s = dynamic ? DataLinkage() : "";');
// 「モジュール名.関数名」とも書ける:  extern fn add(a: i32, b: i32) -> i32 = "calc.add";
ed('parser.h','                if (sf->cname.empty()) sf->cname = string(sf->name);',`                if (auto dot = sf->cname.rfind('.'); sf->dylib.empty() && dot != string::npos && dot > 0) {   // neo9
                    sf->dylib = sf->cname.substr(0, dot);
                    sf->cname = sf->cname.substr(dot + 1);
                }
                if (sf->cname.empty()) sf->cname = string(sf->name);`);
// 部品モジュールが借りる標準の関数を、リンクのときに外へ出す (n9main.h の N9Lend)
ed('build.h','bool mt = false;          // neo9: スレッドを使う\n','bool mt = false;          // neo9: スレッドを使う\n    vector<string> lend;      // neo9: 部品モジュールに貸すもの\n');
ed('build.h','            return libs;\n        #endif\n    }','            libs.insert(libs.end(), opts.lend.begin(), opts.lend.end());   // neo9\n            return libs;\n        #endif\n    }');
ed('main.cpp','        buildopts.mt = cg.usesthreads || cg.usespar;\n','        buildopts.mt = cg.usesthreads || cg.usespar;\n        for (auto sp : cg.usedexterns) if (!sp->sf->dylib.empty()) N9Lend(sp->sf->dylib, buildopts.lend);\n');
// ----- 部品を作る ----- goose build --shared は、公式では共有ライブラリーを作る。neo9 では cc -shared (cc -sub と同じ) で部品のモジュールにする。
// 標準の関数は呼ぶ側から借りるので、ライブラリーは付けない。名前は lib名前.so ではなく、プログラムと同じ付け方にする
ed('build.h','vector<string> libs = { "/h0/PKG/goose/rt/n9gfx.o"','if (opts.shared) return {};   // neo9\n            vector<string> libs = { "/h0/PKG/goose/rt/n9gfx.o"');
ed('build.h','return cat(DirOf(rootfile), "lib", stem, ".so");','return cat(DirOf(rootfile), stem);   // neo9');
ed('build.h','        if (opts.mt) f.push_back("-pthread");','        if (opts.mt) f.push_back("-pthread");\n        if (opts.shared) f.push_back("-DN9_SHARED");');
ed('codegen_emit.h','? "#ifdef _WIN32\\n__declspec(dllexport)\\n#endif\\n" : "";\n        Append(code, hostexport, "void goose_init','? "__attribute__((visibility(\\"default\\")))\\n" : "";   // neo9\n        Append(code, hostexport, "void goose_init');
ed('codegen_emit.h','? "#ifdef _WIN32\\n__declspec(dllexport)\\n#endif\\n" : "";\n    auto refusal','? "__attribute__((visibility(\\"default\\")))\\n" : "";   // neo9\n    auto refusal');
// 部品のデータの山は、呼ぶ側のメモリーに間借りするので、合わせて 128 MB、1 つ 32 MB まで
ed(R,'        if (n9 > (256ull << 20)) n9 = 256ull << 20;','        if (n9 > (256ull << 20)) n9 = 256ull << 20;\n        #ifdef N9_SHARED\n            n9 = (128ull << 20) / (uint64_t)(mainregions > 0 ? mainregions : 1);\n            n9 = n9 > gap + (1ull << 20) ? n9 - gap : 1ull << 20;\n            if (n9 > (32ull << 20)) n9 = 32ull << 20;\n        #endif');
