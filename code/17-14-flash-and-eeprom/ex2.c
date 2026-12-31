#include <stdio.h>

enum { QUIET = 5 };

struct saver {
    int saved;                                  /* what is in the flash */
    int seen;                                   /* the value of the last call */
    int same;                                   /* so many calls in a row */
};

static void save(struct saver *s, int second, int value)
{
    printf("second %d: saved %d\n", second, value);
    s->saved = value;
}

static void saver_update(struct saver *s, int second, int value)
{
    if (value == s->seen) {
        s->same++;
    } else {
        s->seen = value;
        s->same = 1;
    }
    if (value != s->saved && s->same >= QUIET) {
        save(s, second, value);
    }
}

int main(void)
{
    const int values[] = {200, 200, 205, 210, 215, 215, 215, 220, 220, 220, 220, 220, 220,
                          200, 220, 220, 220, 220, 220, 220};
    struct saver s = {.saved = 200, .seen = 200};

    for (int i = 0; i < 20; i++) {
        saver_update(&s, i, values[i]);
    }
    return 0;
}
