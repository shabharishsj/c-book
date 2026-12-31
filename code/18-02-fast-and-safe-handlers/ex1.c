#include <stdio.h>

struct handler {
    const char *name;
    int priority;
    int cycles;
};

enum { START = 12, LONGEST_LOCK = 100, COUNT = 4 };

static const struct handler handlers[COUNT] = {
    {"motor", 0, 50}, {"serial", 64, 40}, {"timer", 64, 300}, {"button", 128, 80}
};

int main(void)
{
    for (int i = 0; i < COUNT; i++) {
        int wait = START + LONGEST_LOCK;

        for (int k = 0; k < COUNT; k++) {
            if (k != i && handlers[k].priority <= handlers[i].priority) {
                wait += handlers[k].cycles;
            }
        }
        printf("%s %d\n", handlers[i].name, wait);
    }
    return 0;
}
