#include <stdbool.h>
#include <stdio.h>

/* If it returns false, there is a reason in why, and *minutes is unchanged. */
static bool parse_time(const char *text, int *minutes, char *why, size_t size)
{
    int hour = 0;
    int minute = 0;
    char rest = '\0';

    if (sscanf(text, "%2d:%2d%c", &hour, &minute, &rest) != 2) {
        snprintf(why, size, "expected HH:MM");
        return false;
    }
    if (hour < 0 || hour > 23) {
        snprintf(why, size, "hour must not be %d", hour);
        return false;
    }
    if (minute < 0 || minute > 59) {
        snprintf(why, size, "minute must not be %d", minute);
        return false;
    }
    *minutes = hour * 60 + minute;
    return true;
}

int main(int argc, char *argv[])
{
    int result = 0;

    for (int i = 1; i < argc; i++) {
        char why[60];
        int minutes = 0;

        if (parse_time(argv[i], &minutes, why, sizeof why)) {
            printf("%s is minute %d\n", argv[i], minutes);
        } else {
            fprintf(stderr, "cannot set the alarm: \"%s\": %s\n", argv[i], why);
            result = 1;
        }
    }
    return result;
}
