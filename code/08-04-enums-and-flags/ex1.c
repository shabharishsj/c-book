#include <stdio.h>

enum step { FIRST, SECOND, TENTH = 10, ELEVENTH };
enum flag { FLAG_A = 1u << 0, FLAG_B = 1u << 1, FLAG_C = 1u << 2 };

int main(void)
{
    unsigned int flags = FLAG_A | FLAG_C;

    printf("%d %d\n", SECOND, ELEVENTH);
    printf("%u\n", flags);
    flags ^= FLAG_A;
    flags ^= FLAG_A | FLAG_C;
    printf("%u\n", flags);
    return 0;
}
