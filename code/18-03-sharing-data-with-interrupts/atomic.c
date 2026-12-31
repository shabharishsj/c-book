#include <stdatomic.h>
#include "say.h"
#include "systick.h"

static _Atomic uint32_t both;
static volatile uint32_t only_handler;
static _Atomic uint32_t flags;

void systick(void);
void systick(void)
{
    atomic_fetch_add(&both, 1);
    atomic_fetch_or(&flags, 1u << 0);           /* bit 0: a tick has come */
    only_handler++;
}

int main(void)
{
    const uint32_t rounds = 200000;
    uint32_t seen = 0;

    systick_start(25000);
    for (uint32_t i = 0; i < rounds; i++) {
        atomic_fetch_add(&both, 1);
        if (atomic_exchange(&flags, 0) & 1u << 0) {     /* fetch all, delete all */
            seen++;
        }
    }
    SYSTICK_CONTROL = 0;
    say_number("missing:", rounds + only_handler - both);
    say(seen > 0 && seen <= only_handler ? "ticks were seen\n" : "strange\n");
    return 0;
}
