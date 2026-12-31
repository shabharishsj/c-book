#include <stdbool.h>
#include <stdio.h>

enum { LIMIT = 64 };                    /* configMAX_SYSCALL_INTERRUPT_PRIORITY */

struct interrupt {
    const char *name;
    int priority;
    bool calls_rtos;
};

static bool is_right(const struct interrupt *n)
{
    return n->priority >= 0 && n->priority <= 255 && (!n->calls_rtos || n->priority >= LIMIT);
}

int main(void)
{
    const struct interrupt list[] = {
        {"motor", 0, false}, {"button", 0, true}, {"serial", 64, true}, {"sensor", 128, true},
        {"radio", 63, true}, {"clock", 300, false}
    };

    for (int i = 0; i < 6; i++) {
        printf("%s: %s\n", list[i].name, is_right(&list[i]) ? "ok" : "WRONG");
    }
    return 0;
}
