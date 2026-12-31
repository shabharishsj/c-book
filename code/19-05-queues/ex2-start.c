#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct queue {
    unsigned char *memory;              /* places * size bytes */
    size_t places;
    size_t size;                        /* of one element */
    size_t in;                          /* sent since the start */
    size_t out;                         /* received since the start */
};

static bool queue_send(struct queue *q, const void *element)
{
    /* TODO */
    (void)q;
    (void)element;
    return false;
}

static bool queue_receive(struct queue *q, void *element)
{
    /* TODO */
    (void)q;
    (void)element;
    return false;
}

struct sample {
    int time;
    double value;
};

int main(void)
{
    static unsigned char memory[3 * sizeof(struct sample)];
    struct queue q = {.memory = memory, .places = 3, .size = sizeof(struct sample)};
    struct sample s = {0};

    for (int i = 1; i <= 5; i++) {
        s = (struct sample){.time = i, .value = i * 1.5};
        printf("send %d: %s\n", i, queue_send(&q, &s) ? "ok" : "full");
    }
    while (queue_receive(&q, &s)) {
        printf("%d %.1f\n", s.time, s.value);
    }
    s = (struct sample){.time = 9, .value = 9.5};
    queue_send(&q, &s);
    queue_receive(&q, &s);
    printf("%d %.1f\n", s.time, s.value);
    return 0;
}
