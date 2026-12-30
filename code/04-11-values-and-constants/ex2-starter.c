#include <stdio.h>

enum {
    SECONDS_PER_MINUTE = 60,
    MINUTES_PER_HOUR = 60
};

int main(void)
{
    printf("an hour: %d s\n", 0);    /* ? */
    printf("a day: %d s\n", 0);      /* ? */
    printf("a week: %d s\n", 0);     /* ? */
    return 0;
}
