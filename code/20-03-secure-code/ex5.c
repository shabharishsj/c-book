#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define CODE_LENGTH     4
#define FREE_TRIES      3
#define FIRST_PAUSE_S  60
#define LONGEST_S    3600

struct door {
    const char *code;
    int wrong;              /* in a row */
    int closed_until;       /* s */
    int pause;              /* s, for the next time */
};

/* Always looks at all bytes, so its duration tells nothing. */
static bool same_secret(const char *a, const char *b, size_t size)
{
    unsigned int difference = 0;

    for (size_t i = 0; i < size; i++) {
        difference |= (unsigned int)((unsigned char)a[i] ^ (unsigned char)b[i]);
    }
    return difference == 0;
}

static bool door_try(struct door *d, const char *code, int now)
{
    printf("%d %s: ", now, code);
    if (now < d->closed_until) {
        printf("closed until %d\n", d->closed_until);
        return false;
    }
    if (strlen(code) == CODE_LENGTH && same_secret(code, d->code, CODE_LENGTH)) {
        d->wrong = 0;
        d->pause = FIRST_PAUSE_S;
        printf("open\n");
        return true;
    }
    d->wrong++;
    printf("wrong");
    if (d->wrong >= FREE_TRIES) {
        d->closed_until = now + d->pause;
        d->pause = d->pause * 2 < LONGEST_S ? d->pause * 2 : LONGEST_S;
        printf(", closed until %d", d->closed_until);
    }
    printf("\n");
    return false;
}

int main(void)
{
    static const struct {
        int now;
        const char *code;
    } tries[] = {
        {0, "1111"}, {1, "2222"}, {2, "3333"}, {3, "7319"},
        {62, "4444"}, {100, "7319"}, {182, "7319"}, {183, "0000"},
    };
    struct door d = {.code = "7319", .pause = FIRST_PAUSE_S};

    for (size_t i = 0; i < sizeof tries / sizeof tries[0]; i++) {
        door_try(&d, tries[i].code, tries[i].now);
    }
    return 0;
}
