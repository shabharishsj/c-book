#include <stdio.h>

int main(int argc, char *argv[])
{
    (void)argv;
    if (argc > 1) {
        setvbuf(stdout, NULL, _IONBF, 0);       /* without a buffer */
    }
    for (int i = 0; i < 100000; i++) {
        putchar('x');
    }
    return 0;
}
