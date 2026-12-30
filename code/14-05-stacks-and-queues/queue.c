#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

struct job {
    int pages;
    struct job *next;
};

struct queue {
    struct job *first;
    struct job **end;
};

static void queue_begin(struct queue *q)
{
    q->first = NULL;
    q->end = &q->first;
}

static bool enqueue(struct queue *q, int pages)
{
    struct job *j = malloc(sizeof *j);

    if (j == NULL) {
        return false;
    }
    j->pages = pages;
    j->next = NULL;
    *q->end = j;
    q->end = &j->next;
    return true;
}

static bool dequeue(struct queue *q, int *pages)
{
    struct job *j = q->first;

    if (j == NULL) {
        return false;
    }
    *pages = j->pages;
    q->first = j->next;
    if (q->first == NULL) {
        q->end = &q->first;             /* it is empty again */
    }
    free(j);
    return true;
}

int main(void)
{
    struct queue q;
    int pages = 0;

    queue_begin(&q);
    if (!enqueue(&q, 3) || !enqueue(&q, 1) || !enqueue(&q, 8)) {
        printf("no memory\n");
    }
    while (dequeue(&q, &pages)) {
        printf("printing %d pages\n", pages);
        if (pages == 1 && !enqueue(&q, 5)) {
            printf("no memory\n");
        }
    }
    return 0;
}
