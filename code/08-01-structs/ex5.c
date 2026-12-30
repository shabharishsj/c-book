#include <stdio.h>

struct departure {
    int line;
    const char *destination;
    int hour;
    int minute;
};

static int minutes(int hour, int minute)
{
    return hour * 60 + minute;
}

int main(void)
{
    struct departure table[] = {
        {5, "Harbour", 14, 50},
        {12, "Airport", 14, 7},
        {5, "Harbour", 15, 20},
        {7, "Museum", 14, 35}
    };
    const int count = (int)(sizeof table / sizeof table[0]);
    int hour = 0;
    int minute = 0;
    int shown = 0;

    printf("Time: ");
    if (scanf("%d:%d", &hour, &minute) != 2
        || hour < 0 || hour > 23 || minute < 0 || minute > 59) {
        return 1;
    }

    /* insertion sort by time */
    for (int i = 1; i < count; i++) {
        struct departure d = table[i];
        int k = i;

        while (k > 0 && minutes(table[k - 1].hour, table[k - 1].minute)
                        > minutes(d.hour, d.minute)) {
            table[k] = table[k - 1];
            k--;
        }
        table[k] = d;
    }

    for (int i = 0; i < count && shown < 2; i++) {
        int wait = minutes(table[i].hour, table[i].minute) - minutes(hour, minute);

        if (wait >= 0) {
            printf("%d %s in %d min\n", table[i].line, table[i].destination, wait);
            shown++;
        }
    }
    if (shown == 0) {
        printf("No more buses today.\n");
    }
    return 0;
}
