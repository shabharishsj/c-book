#include <stdio.h>
#include <string.h>

static int position;

/* At each rising edge of A, B says the direction. */
static void update(const char *old, const char *new)
{
    if (old[0] == '0' && new[0] == '1') {
        position += new[1] == '0' ? 4 : -4;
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
