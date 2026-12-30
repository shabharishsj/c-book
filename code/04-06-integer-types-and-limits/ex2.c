#include <stdio.h>

int main(void)
{
    int speed = 299792458;
    int days = 365;

    long long metres = (long long)speed * days * 24 * 60 * 60;

    printf("%lld m\n", metres);
    return 0;
}
