#include <limits.h>
#include <stdio.h>
#include <string.h>

enum { LETTERS = 26 };

struct range {
    long long low;
    long long high;
};

/* Only values from low to high are still possible. */
static void narrow(struct range *r, long long low, long long high)
{
    r->low = low > r->low ? low : r->low;
    r->high = high < r->high ? high : r->high;
}

static const char *is_less(const struct range *r, long long limit)
{
    if (r->high < limit) {
        return "always";
    }
    if (r->low >= limit) {
        return "never";
    }
    return "open";
}

int main(void)
{
    struct range ranges[LETTERS];
    char what[10] = "";
    char name = 'a';

    for (int i = 0; i < LETTERS; i++) {
        ranges[i] = (struct range){INT_MIN, INT_MAX};
    }
    while (scanf("%9s %c", what, &name) == 2 && name >= 'a' && name <= 'z') {
        struct range *r = &ranges[name - 'a'];
        long long number = 0;

        if (strcmp(what, "shift") == 0) {
            narrow(r, 0, 31);
        } else if (scanf("%lld", &number) != 1) {
            break;
        } else if (strcmp(what, "index") == 0) {
            narrow(r, 0, number - 1);
        } else if (strcmp(what, "less") == 0) {
            narrow(r, INT_MIN, number - 1);
        } else if (strcmp(what, "atleast") == 0) {
            narrow(r, number, INT_MAX);
        } else if (strcmp(what, "ask") == 0) {
            printf("%s\n", is_less(r, number));
        }
        if (r->low > r->high) {
            printf("never reached\n");
            break;
        }
    }
    return 0;
}
