#include <stdio.h>
#include <time.h>

int main(void)
{
    time_t start = 1800000000;
    time_t end = start + 3 * 60 * 60;
    const struct tm *a = gmtime(&start);
    const struct tm *b = gmtime(&end);

    if (a == NULL || b == NULL) {
        return 1;
    }
    printf("from %02d:%02d to %02d:%02d\n",
           a->tm_hour, a->tm_min, b->tm_hour, b->tm_min);
    return 0;
}
