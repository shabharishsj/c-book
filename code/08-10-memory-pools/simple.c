#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

enum { SLOTS = 4 };

struct message {
    int from;
    char text[28];
};

static struct {
    bool used;
    struct message message;
} slots[SLOTS];

static struct message *message_get(void)
{
    for (int i = 0; i < SLOTS; i++) {
        if (!slots[i].used) {
            slots[i].used = true;
            return &slots[i].message;
        }
    }
    return NULL;
}

static void message_put(struct message *m)
{
    for (int i = 0; i < SLOTS; i++) {
        if (&slots[i].message == m) {
            slots[i].used = false;
        }
    }
}

int main(void)
{
    struct message *m[SLOTS + 1] = {NULL};

    for (int i = 0; i <= SLOTS; i++) {
        m[i] = message_get();
        printf("%s ", m[i] != NULL ? "ok" : "full");
    }
    printf("\n");
    message_put(m[2]);
    printf("same place again: %s\n", message_get() == m[2] ? "yes" : "no");
    return 0;
}
