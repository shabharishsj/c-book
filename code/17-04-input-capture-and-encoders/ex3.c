#include <stdio.h>
#include <string.h>

static int position;

/* Every single step counts, forward and backward. */
static void update(const char *old, const char *new)
{
    static const char *const order[4] = {"00", "10", "11", "01"};
    int from = 0;
    int to = 0;

    for (int i = 0; i < 4; i++) {
        from = strcmp(old, order[i]) == 0 ? i : from;
        to = strcmp(new, order[i]) == 0 ? i : to;
    }
    if (to == (from + 1) % 4) {
        position++;
    } else if (from == (to + 1) % 4) {
        position--;
    }
}

int main(void)
{
    const char *const pairs[] = {
        "00", "10", "00", "10", "11", "01", "00", "10", "11", "01", "00",
        "01", "11", "10", "00"
    };

    for (size_t i = 1; i < sizeof pairs / sizeof pairs[0]; i++) {
        update(pairs[i - 1], pairs[i]);
    }
    printf("%d\n", position);
    return 0;
}
