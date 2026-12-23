// はじめの一歩
#include <stdio.h>

int main(int argc, char **argv) {
    printf("こんにちは、neo9\n");
    for (int i = 1; i < argc; i++) printf("引数 %d: %s\n", i, argv[i]);
    return 0;
}
