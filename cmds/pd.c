// pd: 今いるディレクトリ (-x 実行ディレクトリ)
#include "os9.h"
int main(int ac,char**av){static Prdsc d;(void)av;F_GPrDsc(F_ID(),&d);puts(ac>1?d.cxds:d.cwds);return 0;}
