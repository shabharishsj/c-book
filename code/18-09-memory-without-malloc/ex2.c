#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

enum { MESSAGES = 3 };

struct message {
    bool used;
    char text[20];
};

static struct message pool[MESSAGES];

static struct message *message_take(void)
{
    for (int i = 0; i < MESSAGES; i++) {
        if (!pool[i].used) {
            pool[i].used = true;
            return &pool[i];
        }
    }
    return NULL;
}

static void message_give_back(struct message *m)
{
    for (int i = 0; i < MESSAGES; i++) {
        if (m == &pool[i]) {
            pool[i].used = false;
        }
    }
}

int main(void)
{
    struct message *all[4];
    struct message foreign = {.used = true};

    for (int i = 0; i < 4; i++) {
        all[i] = message_take();
        printf("%d ", all[i] != NULL);
    }
    message_give_back(all[1]);
    message_give_back(NULL);
    message_give_back(&foreign);
    printf("%d %d ", message_take() == &pool[1], message_take() == NULL);
    printf("%d\n", foreign.used);
    return 0;
}
