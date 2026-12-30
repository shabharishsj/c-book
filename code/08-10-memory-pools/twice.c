#include <stdio.h>

union slot {
    union slot *next;
    int value;
};

static union slot slots[3];
static union slot *first;

static int *get(void)
{
    union slot *s = first;

    if (s == NULL) {
        return NULL;
    }
    first = s->next;
    return &s->value;
}

static void put(int *value)
{
    union slot *s = (union slot *)value;

    s->next = first;
    first = s;
}

int main(void)
{
    for (int i = 0; i < 3; i++) {
        put(&slots[i].value);
    }

    int *a = get();

    put(a);
    put(a);

    int *b = get();
    int *c = get();

    *b = 10;
    *c = 20;
    printf("%d %d\n", *b, *c);
    return 0;
}
