#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(int argc, char *argv[])
{
    unsigned seed = (unsigned)time(NULL);

    if (argc == 2) {
        seed = (unsigned)strtoul(argv[1], NULL, 10);
    }
    srand(seed);
    printf("seed %u:", seed);
    for (int i = 0; i < 8; i++) {
        printf(" %d", rand() % 100);
    }
    printf("\n");
    return 0;
}
