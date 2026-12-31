#include "say.h"
#include "switch.h"
#include "systick.h"

enum { WORDS = 128 };

__attribute__((aligned(8))) static uint32_t stack_a[WORDS];
__attribute__((aligned(8))) static uint32_t stack_b[WORDS];
static volatile uint32_t ticks;
static volatile uint32_t rounds_of_b;

void systick(void);
void systick(void)
{
    ticks++;
    change();                           /* pendsv follows directly after this */
}

static void task_a(void)
{
    uint32_t rounds = 0;

    while (ticks < 100) {
        rounds++;                       /* knows nothing of B */
    }
    say(rounds > 10000 ? "A has counted\n" : "A has hardly counted\n");
    say(rounds_of_b > 10000 ? "B has counted\n" : "B has hardly counted\n");
    stop();
}

static void task_b(void)
{
    for (;;) {
        rounds_of_b++;                  /* knows nothing of A */
    }
}

int main(void)
{
    prepare(0, task_a, stack_a, WORDS);
    prepare(1, task_b, stack_b, WORDS);
    systick_start(1000);
    start();
    return 0;
}
