#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX_EVENTS = 100 };

enum kind { KEY, TEMPERATURE };

struct event {
    enum kind kind;
};

struct key_event {
    struct event base;                  /* must be the first member */
    char key;
};

struct temperature_event {
    struct event base;                  /* must be the first member */
    int tenths;
};

/* Both return NULL if there is no memory. */
static struct event *key_new(char key)
{
    struct key_event *k = malloc(sizeof *k);

    if (k == NULL) {
        return NULL;
    }
    *k = (struct key_event){{KEY}, key};
    return &k->base;
}

static struct event *temperature_new(int tenths)
{
    struct temperature_event *t = malloc(sizeof *t);

    if (t == NULL) {
        return NULL;
    }
    *t = (struct temperature_event){{TEMPERATURE}, tenths};
    return &t->base;
}

static void event_print(const struct event *e)
{
    switch (e->kind) {
    case KEY:
        printf("key %c\n", ((const struct key_event *)e)->key);
        break;
    case TEMPERATURE: {
        int tenths = ((const struct temperature_event *)e)->tenths;

        printf("temperature %d.%d\n", tenths / 10, tenths % 10);
        break;
    }
    }
}

/* Reads one line. NULL at the end, or if something went wrong. */
static struct event *event_read(void)
{
    char what[10] = "";

    if (scanf("%9s", what) != 1) {
        return NULL;
    }
    if (strcmp(what, "key") == 0) {
        char key = '\0';

        return scanf(" %c", &key) == 1 ? key_new(key) : NULL;
    }

    int tenths = 0;

    return scanf("%d", &tenths) == 1 ? temperature_new(tenths) : NULL;
}

int main(void)
{
    struct event *events[MAX_EVENTS] = {NULL};
    int count = 0;

    while (count < MAX_EVENTS) {
        struct event *e = event_read();

        if (e == NULL) {
            break;
        }
        events[count] = e;
        count++;
    }
    while (count > 0) {
        count--;
        event_print(events[count]);
        free(events[count]);
    }
    return 0;
}
