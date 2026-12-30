#include <assert.h>
#include <stdio.h>

int digit_sum(int number)
{
    assert(number >= 0);
    if (number < 10) {
        return number;
    }
    return number % 10 + digit_sum(number / 10);
}

int main(void)
{
    assert(digit_sum(0) == 0);
    assert(digit_sum(8) == 8);
    assert(digit_sum(10) == 1);
    assert(digit_sum(2047) == 13);
    assert(digit_sum(999999999) == 81);
    printf("All tests passed.\n");
    return 0;
}
