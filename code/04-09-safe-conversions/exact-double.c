#include <stdio.h>

int main(void)
{
    long long id = 9007199254740993;
    double as_double = (double)id;

    printf("%lld\n", id);
    printf("%.0f\n", as_double);
    return 0;
}
