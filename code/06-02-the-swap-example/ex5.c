#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

int gcd(int a, int b)
{
    while (b != 0) {
        int rest = a % b;

        a = b;
        b = rest;
    }
    return a < 0 ? -a : a;
}

/* Changes the caller's fraction. Hands back false if bottom is 0. */
bool reduce(int *top, int *bottom)
{
    if (*bottom == 0) {
        return false;
    }

    int divisor = gcd(*top, *bottom);

    if (*bottom < 0) {
        divisor = -divisor;
    }
    *top /= divisor;
    *bottom /= divisor;
    return true;
}

void test_reduce(void)
{
    int top = 3;
    int bottom = -4;
    bool ok = reduce(&top, &bottom);

    assert(ok && top == -3 && bottom == 4);

    top = 0;
    bottom = 5;
    ok = reduce(&top, &bottom);
    assert(ok && top == 0 && bottom == 1);

    top = 7;
    bottom = 0;
    ok = reduce(&top, &bottom);
    assert(!ok && top == 7 && bottom == 0);
}

int main(void)
{
    int top = 0;
    int bottom = 0;

    test_reduce();

    printf("Fraction: ");
    if (scanf("%d %d", &top, &bottom) != 2 || !reduce(&top, &bottom)) {
        printf("Not a fraction.\n");
        return 1;
    }
    printf("%d/%d\n", top, bottom);
    return 0;
}
