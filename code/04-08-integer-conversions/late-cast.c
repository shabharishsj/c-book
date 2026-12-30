#include <stdio.h>

int main(void)
{
    int width = 100000;
    int height = 50000;

    long long area = (long long)(width * height);
    printf("%lld\n", area);
    return 0;
}
