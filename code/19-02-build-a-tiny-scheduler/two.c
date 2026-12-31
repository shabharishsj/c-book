#include "say.h"
#include "switch.h"

enum { WORDS = 128 };

__attribute__((aligned(8))) static uint32_t stack_a[WORDS];
__attribute__((aligned(8))) static uint32_t stack_b[WORDS];

static void task_a(void)
{
    for (uint32_t i = 1; i <= 3; i++) {
        say_number("A", i);
        change();
    }
    stop();
}

static void task_b(void)
{
    for (uint32_t i = 100;; i += 100) {
        say_number("  B", i);
        change();
    }
}

int main(void)
{
    prepare(0, task_a, stack_a, WORDS);
    prepare(1, task_b, stack_b, WORDS);
    start();
    return 0;
}
