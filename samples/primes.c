// 1 億までの素数を数える (ビットで持つエラトステネスのふるい)
#include <os9.h>
#define N 100000000
static u64 bits[N / 128 + 1];               // 奇数だけ

int main(void) {
    double t = F_Tick();
    int limit = sqrt(N);
    for (int i = 3; i <= limit; i += 2)
        if (!(bits[i >> 7] >> (i >> 1 & 63) & 1))
            for (int j = i * i; j < N; j += i * 2)
                bits[j >> 7] |= 1ull << (j >> 1 & 63);
    int n = N / 2;                          // 1 を 2 の代わりに数える
    for (int i = 0; i < N / 128; i++) n -= __builtin_popcountll(bits[i]);
    printf("%d までの素数は %d 個  (%.0f ms)\n", N, n, F_Tick() - t);
    return 0;
}
