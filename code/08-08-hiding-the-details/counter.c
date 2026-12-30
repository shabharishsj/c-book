#include <stdio.h>
#include <stdlib.h>

/* ---- what everybody may know ---- */

struct counter;

struct counter *counter_new(int limit);        /* NULL if there is no memory */
void counter_free(struct counter *c);
void counter_click(struct counter *c);
int counter_value(const struct counter *c);

/* ---- the user ---- */

int main(void)
{
    struct counter *visitors = counter_new(3);

    if (visitors == NULL) {
        return 1;
    }
    for (int i = 0; i < 5; i++) {
        counter_click(visitors);
        printf("%d ", counter_value(visitors));
    }
    printf("\n");
    counter_free(visitors);
    return 0;
}

/* ---- the inside, only for the maker ---- */

struct counter {
    int value;
    int limit;
};

struct counter *counter_new(int limit)
{
    struct counter *c = calloc(1, sizeof *c);

    if (c != NULL) {
        c->limit = limit;
    }
    return c;
}

void counter_free(struct counter *c)
{
    free(c);
}

void counter_click(struct counter *c)
{
    if (c->value < c->limit) {
        c->value++;
    }
}

int counter_value(const struct counter *c)
{
    return c->value;
}
