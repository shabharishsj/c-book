#include <stdio.h>

int main(void)
{
    int people = 8100000000;
    int hours_per_year = 8766;
    long long seconds = hours_per_year * 3600 * 100;

    printf("people: %d\n", people);
    printf("size of the counter: %d bytes\n", sizeof people);
    printf("seconds in 100 years: %d\n", seconds);
    return 0;
}
