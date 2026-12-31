#include <stdio.h>

int main(void)
{
    const long cycles = 10000;

    printf("%ld days\n", cycles / (24 * 60));
    printf("%ld days\n", cycles / 24);
    printf("%ld days\n", cycles * 2 * 100 / (24 * 60));
    return 0;
}
