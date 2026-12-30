#include <stdint.h>
#include <stdio.h>
#include <time.h>

static void show(const char *label, time_t moment)
{
    const struct tm *utc = gmtime(&moment);
    char text[40] = "";

    if (utc != NULL && strftime(text, sizeof text, "%F %T", utc) > 0) {
        printf("  %s %s", label, text);
    }
}

int main(void)
{
    printf("time_t has %zu bytes here\n", sizeof(time_t));
    for (int64_t s = INT32_MAX - 1LL; s <= INT32_MAX + 1LL; s++) {
        show("64 bits:", s);
        show("32 bits:", (int32_t)s);   /* cut, as in an old device */
        printf("\n");
    }
    return 0;
}
