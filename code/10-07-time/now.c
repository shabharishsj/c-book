#include <stdio.h>
#include <time.h>

int main(void)
{
    time_t now = time(NULL);

    if (now == (time_t)-1) {
        printf("This computer does not know the time.\n");
        return 1;
    }
    printf("%lld seconds since the start of 1970\n", (long long)now);
    return 0;
}
