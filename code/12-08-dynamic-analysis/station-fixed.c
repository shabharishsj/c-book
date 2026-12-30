#include <stdio.h>
#include <stdlib.h>

struct station {
    int count;
    int lowest;                 /* has a meaning only if count > 0 */
};

static struct station *station_new(void)
{
    struct station *s = malloc(sizeof *s);

    if (s != NULL) {
        *s = (struct station){0};
    }
    return s;
}

static void station_add(struct station *s, int value)
{
    if (s->count == 0 || value < s->lowest) {
        s->lowest = value;
    }
    s->count++;
}

int main(void)
{
    struct station *s = station_new();

    if (s == NULL) {
        return EXIT_FAILURE;
    }
    station_add(s, 12);
    station_add(s, 9);
    station_add(s, 14);
    printf("%d values, lowest: %d\n", s->count, s->lowest);
    free(s);
    return EXIT_SUCCESS;
}
