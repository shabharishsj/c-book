#include <stdio.h>

int main(void)
{
    const char *wire = "11110100101000000000000000000001011011111111111";
    char before = '1';
    int presses = 0;

    for (const char *now = wire; *now != '\0'; now++) {
        if (before == '1' && *now == '0') {     /* high, then low: pressed */
            presses++;
        }
        before = *now;
    }
    printf("pressed %d times\n", presses);
    return 0;
}
