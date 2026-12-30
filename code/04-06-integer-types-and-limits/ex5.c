#include <assert.h>
#include <limits.h>
#include <stdio.h>

unsigned long long moves(int discs)
{
    unsigned long long result = 0;

    for (int i = 0; i < discs; i++) {
        result = 2 * result + 1;
    }
    return result;
}

unsigned long long years(unsigned long long seconds)
{
    return seconds / 31557600;
}

int main(void)
{
    int discs = 0;

    assert(moves(3) == 7);
    assert(moves(8) == 255);
    assert(years(31557600) == 1);

    printf("Discs: ");
    if (scanf("%d", &discs) != 1 || discs < 1 || discs > 64) {
        return 1;
    }
    printf("moves: %llu\n", moves(discs));
    printf("years: %llu\n", years(moves(discs)));
    return 0;
}
