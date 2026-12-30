#include <stdio.h>

int main(void)
{
    char tens = '4';
    char ones = '2';

    int number = (tens - '0') * 10 + (ones - '0');
    printf("number: %d\n", number);

    number++;
    printf("plus one: %d\n", number);
    printf("digits: %c and %c\n", number / 10 + '0', number % 10 + '0');
    return 0;
}
