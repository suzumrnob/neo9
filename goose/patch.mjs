// Goose のソースへの小さな変更。上流が変わって当たらなくなったら、止まって知らせる
import fs from 'node:fs';import {execFileSync} from 'node:child_process';
const [W,SRC]=process.argv.slice(2),ed=(f,a,b)=>{const p=W+'/'+f,s=fs.readFileSync(p,'utf8');if(!s.includes(a))throw new Error(`${f}: 変更する所が見つかりません: ${a}`);fs.writeFileSync(p,s.replace(a,()=>b));};
const ver=execFileSync('git',['-C',SRC,'log','-1','--format=%h %cs'],{encoding:'utf8'}).trim();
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
ed(R,'    reserve -= reserve % gs_region_page;','    {   /* neo9 */\n        uint64_t n9 = (928ull << 20) / (uint64_t)(mainregions > 0 ? mainregions : 1) - gap;\n        if (n9 > (256ull << 20)) n9 = 256ull << 20;\n        if (reserve > n9) reserve = n9;\n    }\n    reserve -= reserve % gs_region_page;');
// 山の先頭を書き戻すたびに、はみ出していないかを確かめる (保護ページの代わり)
ed('main.cpp','    return out;\n        };\n        if (!outfile.empty() && !nocgen) {','    return N9Tops(out);\n        };\n        if (!outfile.empty() && !nocgen) {');
ed('main.cpp','\nint Main(int argc, char **argv) {','\n#include "n9main.h"\n\nint Main(int argc, char **argv) {');
fs.copyFileSync(new URL('n9main.h',import.meta.url),W+'/n9main.h');
ed('main.cpp','    return goose::Main(argc, argv);\n}','    return goose::N9Run(argc, argv);\n}');
// C コンパイラーに渡す引数。スレッドがないので par for は普通の繰り返しになる
ed('build.h','            f = { "-O2" };\n        }','            f = { "-O2" };\n        }\n        for (auto x : { "-w", "-I/h0/PKG/goose/rt", "-include", "/h0/PKG/goose/rt/neo9_rt.h" }) f.push_back(x);');
ed('build.h','    if (!opts.dryrun) fprintf(msgs, "built','    if (!opts.dryrun && !n9quiet) fprintf(msgs, "built');ed('build.h','namespace goose {','namespace goose {\ninline bool n9quiet = false;');
ed('build.h','vector<string> libs = { "-lm", "-pthread" };','vector<string> libs = { "/h0/PKG/goose/rt/n9gfx.o", "-lwasi-emulated-signal", "-lwasi-emulated-process-clocks", "-lwasi-emulated-getpid", "-Wl,-z,stack-size=8388608" };');
ed(R,'#if (GS_NEED_THREADS || GS_NEED_PAR) && !defined(__TINYC__)','#if (GS_NEED_THREADS || GS_NEED_PAR) && !defined(__TINYC__) && !defined(__wasi__)');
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
