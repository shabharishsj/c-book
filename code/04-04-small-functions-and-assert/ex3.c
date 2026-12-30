#include <assert.h>
#include <stdio.h>

/* Hands back how many digits a number has. The sign does not count. */
int count_digits(int number)
{
    int digits = 0;

    do {
        number /= 10;
        digits++;
    } while (number != 0);
    return digits;
}

int main(void)
{
    assert(count_digits(7) == 1);
    assert(count_digits(10) == 2);
    assert(count_digits(2047) == 4);
    assert(count_digits(0) == 1);
    assert(count_digits(-305) == 3);
    printf("All tests passed.\n");
    return 0;
}
