#include <stdio.h>

struct entry {
    int raw;
    int tenths;
};

static const struct entry table[] = {
    {200, -200}, {300, 0}, {420, 200}, {560, 400}, {700, 600}, {820, 800},
};

enum { ENTRIES = sizeof table / sizeof table[0] };

int main(void)
{
    int raw = 0;

    while (scanf("%d", &raw) == 1) {
        int low = 0;
        int high = ENTRIES;

        if (raw < table[0].raw || raw > table[ENTRIES - 1].raw) {
            printf("out of range\n");
            continue;
        }
        while (low < high) {
            int middle = low + (high - low) / 2;

            if (table[middle].raw < raw) {
                low = middle + 1;
            } else {
                high = middle;
            }
        }

        int tenths = table[low].tenths;

        if (table[low].raw != raw) {
            const struct entry *a = &table[low - 1];
            const struct entry *b = &table[low];

            tenths = a->tenths + (raw - a->raw) * (b->tenths - a->tenths) / (b->raw - a->raw);
        }

        int size = tenths < 0 ? -tenths : tenths;

        printf("%s%d.%d\n", tenths < 0 ? "-" : "", size / 10, size % 10);
    }
    return 0;
}
