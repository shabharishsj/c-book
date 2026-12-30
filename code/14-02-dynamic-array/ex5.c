#include <stdio.h>

enum { SMALLEST = 8 };

struct simulation {
    const char *name;
    long divisor;               /* shrink at capacity / divisor */
    long count;
    long capacity;
    long copied;
};

static void append(struct simulation *s)
{
    if (s->count == s->capacity) {
        s->capacity *= 2;
        s->copied += s->count;
    }
    s->count++;
}

static void remove_one(struct simulation *s)
{
    if (s->count == 0) {
        return;
    }
    s->count--;
    if (s->capacity > SMALLEST && s->count <= s->capacity / s->divisor) {
        s->capacity /= 2;
        s->copied += s->count;
    }
}

int main(void)
{
    struct simulation rules[] = {
        {.name = "H", .divisor = 2, .capacity = SMALLEST},
        {.name = "Q", .divisor = 4, .capacity = SMALLEST},
    };
    char what = ' ';
    long times = 0;

    while (scanf(" %c %ld", &what, &times) == 2) {
        for (int r = 0; r < 2; r++) {
            for (long i = 0; i < times; i++) {
                if (what == '+' || what == '~') {
                    append(&rules[r]);
                }
                if (what == '-' || what == '~') {
                    remove_one(&rules[r]);
                }
            }
        }
    }
    for (int r = 0; r < 2; r++) {
        printf("%s: %ld copied, capacity %ld\n", rules[r].name, rules[r].copied,
               rules[r].capacity);
    }
    return 0;
}
