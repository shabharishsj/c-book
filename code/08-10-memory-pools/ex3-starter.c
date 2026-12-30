#include <stdio.h>
#include <stddef.h>

enum { BULLETS = 3 };

struct bullet {
    int x;
    int y;
};

union slot {
    union slot *next;
    struct bullet bullet;
};

static union slot slots[BULLETS];
static union slot *first;

static void put(struct bullet *b)
{
    union slot *s = (union slot *)b;

    first = s;
    s->next = first;
}

static struct bullet *get(void)
{
    union slot *s = first;

    first = s->next;
    if (s == NULL) {
        return NULL;
    }
    return &s->bullet;
}

int main(void)
{
    int shots = 0;

    for (int i = 0; i <= BULLETS; i++) {
        put(&slots[i].bullet);
    }
    while (shots < 10 && get() != NULL) {
        shots++;
    }
    printf("%d shots, then empty\n", shots);
    put(&slots[1].bullet);
    printf("%s\n", get() == &slots[1].bullet && get() == NULL ? "ok" : "wrong");
    return 0;
}
