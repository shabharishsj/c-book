#include <stdbool.h>
#include <stdio.h>

enum { ROOM = 100 };

struct stack {
    int items[ROOM];
    int count;
};

struct queue {
    struct stack in;
    struct stack out;
};

static bool enqueue(struct queue *q, int value)
{
    if (q->in.count == ROOM) {
        return false;
    }
    q->in.items[q->in.count++] = value;
    return true;
}

static bool dequeue(struct queue *q, int *value)
{
    if (q->out.count == 0) {
        while (q->in.count > 0) {
            q->out.items[q->out.count++] = q->in.items[--q->in.count];
        }
    }
    if (q->out.count == 0) {
        return false;
    }
    *value = q->out.items[--q->out.count];
    return true;
}

int main(void)
{
    static struct queue q;
    int value = 0;

    for (int i = 1; i <= 6; i++) {
        enqueue(&q, i);
        if (i % 3 == 0 && dequeue(&q, &value)) {
            printf("%d ", value);
        }
    }
    while (dequeue(&q, &value)) {
        printf("%d ", value);
    }
    printf("\n");
    return 0;
}
