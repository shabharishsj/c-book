#include <stdio.h>

static int now = 118;                           /* 1:58 */

static int read_minutes(void)
{
    now++;
    return now / 60;
}

static int read_seconds(void)
{
    now++;
    return now % 60;
}

static int total(void)
{
    int minutes = 0;
    int seconds = 0;

    do {
        minutes = read_minutes();
        seconds = read_seconds();
    } while (read_minutes() != minutes);
    return minutes * 60 + seconds;
}

int main(void)
{
    int before = now;
    int result = total();

    printf("%s\n", result > before && result <= now ? "right" : "wrong");
    return 0;
}
