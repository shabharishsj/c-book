#include <stdbool.h>
#include <stdio.h>

struct item {
    int value;
    struct item *next;
};

struct queue {
    struct item *first;
    struct item **end;
};

static void enqueue(struct queue *q, struct item *i)
{
    i->next = NULL;
    *q->end = i;
    q->end = &i->next;
}

static struct item *dequeue(struct queue *q)
{
    struct item *i = q->first;

    if (i != NULL) {
        q->first = i->next;
        if (q->first == NULL) {
            q->end = &q->first;
        }
    }
    return i;
}

int main(void)
{
    static struct item items[3] = {{1, NULL}, {2, NULL}, {3, NULL}};
    struct queue q = {.first = NULL, .end = &q.first};

    for (int round = 1; round <= 2; round++) {
        for (int k = 0; k < 3; k++) {
            enqueue(&q, &items[k]);
        }
        printf("round %d:", round);
        for (struct item *i = dequeue(&q); i != NULL; i = dequeue(&q)) {
            printf(" %d", i->value);
        }
        printf("\n");
    }
    return 0;
}
