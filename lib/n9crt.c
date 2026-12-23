// WASI の標準ライブラリーは、始まったときに今いる所を / だと思っている。それを本当の作業ディレクトリに直す
extern char*__wasilibc_cwd __attribute__((weak));
__attribute__((import_module("os9"),import_name("F$ID"))) int F_ID(void);
__attribute__((import_module("os9"),import_name("F$GPrDsc"))) int F_GPrDsc(int,void*);
static unsigned d[176];                                          // プロセス記述子 (os9.h の Prdsc)
__attribute__((constructor(50))) static void n9init(void){if(&__wasilibc_cwd){F_GPrDsc(F_ID(),d);__wasilibc_cwd=(char*)d+188;}}
