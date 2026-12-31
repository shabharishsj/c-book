#include <stdio.h>
#include <time.h>

const char *greeting(void);
time_t __wrap_time(time_t *result);     /* takes the place of time */

static time_t played_time;

time_t __wrap_time(time_t *result)
{
    if (result != NULL) {
        *result = played_time;
    }
    return played_time;
}

int main(void)
{
    played_time = 8 * 3600;             /* 1 January 1970, 8:00 */
    printf("%s\n", greeting());
    played_time = 20 * 3600;
    printf("%s\n", greeting());
    return 0;
}
