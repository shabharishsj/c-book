#include <stdio.h>

int main(void)
{
    long long people = 8100000000;
    int hours_per_year = 8766;
    long long seconds = hours_per_year * 3600LL * 100;

    printf("people: %lld\n", people);
    printf("size of the counter: %zu bytes\n", sizeof people);
    printf("seconds in 100 years: %lld\n", seconds);
    return 0;
}
