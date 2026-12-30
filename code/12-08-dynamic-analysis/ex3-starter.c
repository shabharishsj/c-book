#include <stdio.h>
#include <stdlib.h>

struct log {
    int longest;
    int total_ms;
    int *hours;
};

static struct log *log_new(const int *hours, int count)
{
    struct log *l = malloc(sizeof *l);

    if (l == NULL) {
        return NULL;
    }
    l->total_ms = 0;
    l->hours = malloc((size_t)count * sizeof *l->hours);
    if (l->hours == NULL) {
        free(l);
        return NULL;
    }
    for (int i = 0; i < count; i++) {
        l->hours[i] = hours[i];
        if (hours[i] > l->longest) {
            l->longest = hours[i];
        }
        l->total_ms += hours[i] * 3600 * 1000;
    }
    return l;
}

int main(void)
{
    const int hours[] = {3, 11, 700};
    int count = (int)(sizeof hours / sizeof hours[0]);
    struct log *l = log_new(hours, count);

    if (l == NULL) {
        return EXIT_FAILURE;
    }
    if (hours[count] > 0) {
        printf("there is one more flight\n");
    }
    printf("longest: %d hours\n", l->longest);
    printf("total: %d ms\n", l->total_ms);
    free(l->hours);
    free(l);
    return EXIT_SUCCESS;
}
