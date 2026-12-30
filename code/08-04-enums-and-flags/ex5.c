#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum { DAYS = 7 };

static bool parse_days(const char *text, uint8_t *days)
{
    unsigned int found = 0;

    if (strlen(text) != DAYS) {
        return false;
    }
    for (int i = 0; i < DAYS; i++) {
        if (text[i] != '-') {
            found |= 1u << i;
        }
    }
    *days = (uint8_t)found;
    return true;
}

static int days_count(uint8_t days)
{
    int count = 0;

    for (int i = 0; i < DAYS; i++) {
        if (days & (1u << i)) {
            count++;
        }
    }
    return count;
}

static int next_day(uint8_t days, int today)
{
    for (int ahead = 1; ahead <= DAYS; ahead++) {
        if (days & (1u << ((today + ahead) % DAYS))) {
            return ahead;
        }
    }
    return 0;
}

int main(int argc, char *argv[])
{
    uint8_t days = 0;

    if (argc != 3 || !parse_days(argv[1], &days)
        || strlen(argv[2]) != 1 || argv[2][0] < '0' || argv[2][0] > '6') {
        fprintf(stderr, "Usage: ex5 MTWTFSS day (0 to 6)\n");
        return 1;
    }

    int next = next_day(days, argv[2][0] - '0');

    if (next == 0) {
        printf("never\n");
    } else {
        printf("%d days a week, next in %d days\n", days_count(days), next);
    }
    return 0;
}
