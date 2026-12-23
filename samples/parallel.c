// 自分自身を fork して、全部のコアで円周率を計算する。結果はパイプで集める
#include <os9.h>

static double part(int k, int n, long long steps) {
    double h = 1.0 / steps, sum = 0;
    for (long long i = k; i < steps; i += n) { double x = h * (i + 0.5); sum += 4 / (1 + x * x); }
    return sum * h;
}

int main(int argc, char **argv) {
    long long steps = 1000000000;
    if (argc == 3) {                        // 子: 計算して標準出力 (パイプ) へ
        double r = part(atoi(argv[1]), atoi(argv[2]), steps);
        I_Write(1, &r, sizeof r);
        return 0;
    }
    int n = argc > 1 ? atoi(argv[1]) : 8, rw[2], save;
    double t = F_Tick();
    fflush(stdout);
    I_Pipe(rw);
    save = I_Dup(1); I_Close(1); I_Dup(rw[1]); I_Close(rw[1]);   // 標準出力をパイプに
    for (int i = 0; i < n; i++) {
        char p[32];
        int len = sprintf(p, "%d %d", i, n);
        int pid = F_Fork("parallel", p, len, 0);
        if (pid < 0) die(pid, "parallel");
        I_SetStt(2, SS_Fg, pid);            // Ctrl+C が子にも届くように
    }
    I_Close(1); I_Dup(save); I_Close(save);                      // 元に戻す
    double pi = 0, r;
    while (I_Read(rw[0], &r, sizeof r) == sizeof r) pi += r;     // 子がみな終わると EOF
    while (F_Wait(0) > 0) {}
    printf("pi = %.12f   %d プロセス %.0f ms\n", pi, n, F_Tick() - t);
    printf("parallel 1 と比べてみてください\n");
    return 0;
}
