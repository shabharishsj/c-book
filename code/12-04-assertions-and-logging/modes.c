#include <stdint.h>
#include <stdio.h>

enum mode { MODE_AUTO, MODE_FROST, MODE_OFF, MODE_COUNT };

static const char *const names[] = {"auto", "frost", "off"};

_Static_assert(sizeof names / sizeof names[0] == MODE_COUNT,
               "each mode needs a name");

/* A line of the file format. Its size must never change. */
struct record {
    uint32_t time;
    int16_t room;
    uint8_t minutes_on;
    uint8_t mode;
};

_Static_assert(sizeof(struct record) == 8, "the file format has 8 bytes");

int main(void)
{
    for (int i = 0; i < MODE_COUNT; i++) {
        printf("%d %s\n", i, names[i]);
    }
    return 0;
}
