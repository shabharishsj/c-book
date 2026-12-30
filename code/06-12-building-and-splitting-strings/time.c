#include <stdbool.h>
#include <stdio.h>

bool read_time(const char *text, int *minutes)
{
    int h = 0;
    int m = 0;
    char unit = '\0';
    char extra = '\0';

    if (sscanf(text, "%d:%d%c", &h, &m, &extra) == 2) {
        /* 14:30 */
    } else if (sscanf(text, "%d %c%c", &h, &unit, &extra) == 2 && unit == 'h') {
        m = 0;    /* 14 h */
    } else {
        return false;
    }
    if (h < 0 || h > 23 || m < 0 || m > 59) {
        return false;
    }
    *minutes = h * 60 + m;
    return true;
}

int main(void)
{
    const char *tests[] = {"14:30", "9 h", "14:75", "14:30x", "noon"};

    for (size_t i = 0; i < sizeof tests / sizeof tests[0]; i++) {
        int minutes = -1;
        bool ok = read_time(tests[i], &minutes);

        printf("%-7s %d %d\n", tests[i], ok, minutes);
    }
    return 0;
}
