#include <stddef.h>
#include <stdio.h>
#include <string.h>

enum { SLOTS = 4 };

struct message {
    int from;
    char text[28];
};

union slot {
    union slot *next;           /* valid while the slot is free */
    struct message message;     /* valid while it is in use */
};

struct pool {
    union slot slots[SLOTS];
    union slot *first;          /* the first free one, NULL: full */
};

static void pool_init(struct pool *p)
{
    p->first = NULL;
    for (int i = SLOTS - 1; i >= 0; i--) {
        p->slots[i].next = p->first;
        p->first = &p->slots[i];
    }
}

static struct message *pool_get(struct pool *p)
{
    union slot *s = p->first;

    if (s == NULL) {
        return NULL;
    }
    p->first = s->next;
    return &s->message;
}

static void pool_put(struct pool *p, struct message *m)
{
    union slot *s = (union slot *)m;

    s->next = p->first;
    p->first = s;
}

int main(void)
{
    static struct pool pool;

    pool_init(&pool);

    struct message *a = pool_get(&pool);
    struct message *b = pool_get(&pool);

    if (a == NULL || b == NULL) {
        return 1;
    }
    a->from = 1;
    strcpy(a->text, "Pump started");
    b->from = 2;
    strcpy(b->text, "Drop counted");
    printf("%d: %s\n%d: %s\n", a->from, a->text, b->from, b->text);

    pool_put(&pool, a);
    printf("a's place comes next: %s\n", pool_get(&pool) == a ? "yes" : "no");
    return 0;
}
