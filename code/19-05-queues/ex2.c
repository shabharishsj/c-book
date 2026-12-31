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
    if (q->in - q->out == q->places) {
        return false;
    }
    memcpy(q->memory + q->in % q->places * q->size, element, q->size);
    q->in++;
    return true;
}

static bool queue_receive(struct queue *q, void *element)
{
    if (q->in == q->out) {
        return false;
    }
    memcpy(element, q->memory + q->out % q->places * q->size, q->size);
    q->out++;
    return true;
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
