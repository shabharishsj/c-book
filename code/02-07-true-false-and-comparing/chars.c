#include <stdbool.h>
#include <stdio.h>

int main(void)
{
    char answer = 'y';

    bool said_yes = answer == 'y';
    bool is_digit_or_later = answer >= '0';

    printf("%d %d\n", said_yes, is_digit_or_later);
    return 0;
}
