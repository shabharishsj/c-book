#include <stdio.h>

long long total(const int list[], size_t count)
{
    long long sum = 0;

    for (size_t i = 0; i < count; i++) {
        sum += list[i];
    }
    return sum;
}

int main(void)
{
    int week[] = {12, 15, 21, 24, 19, 14, 9};
    int weekend[] = {21, 24};

    printf("%lld\n", total(week, sizeof week / sizeof week[0]));
    printf("%lld\n", total(weekend, sizeof weekend / sizeof weekend[0]));
    printf("%lld\n", total(week, 3));
    return 0;
}
