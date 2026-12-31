#include "mpu.h"
#include "say.h"

struct sensor {
    uint32_t value;
};

static struct sensor *volatile found;                   /* NULL */
static uint32_t limits[8] __attribute__((aligned(32))) = {10, 20, 30};
static uint16_t message[2] = {0x4770, 0x4770};

/* Takes the place of the one in say.c. */
void fault(void);
void fault(void)
{
    uint32_t reason = *(volatile uint32_t *)0xE000ED28;

    if (reason & 1u << 7) {
        say_hex("STOPPED at address", *(volatile uint32_t *)0xE000ED34);
    } else if (reason & 1u << 0) {
        say("STOPPED: no code may be executed there\n");
    } else {
        say_hex("another fault", reason);
    }
    stop();
}

int main(void)
{
    struct sensor *s = found;
    void (*volatile jump)(void) = (void (*)(void))((uint32_t)message | 1);
    bool ok = mpu_region(0, 0x20000000, 32 * 1024, MPU_ALL_NOTHING, false)      /* the RAM */
              && mpu_region(1, 0x00000000, 32, MPU_NOTHING, false)              /* NULL */
              && mpu_region(2, (uint32_t)limits, 32, MPU_READ_NOTHING, false);

    say(ok ? "rules are set\n" : "impossible rules\n");
    mpu_start();
    say_number("reading the limits is allowed:", limits[1]);
    if (MISTAKE == 1) {
        say_hex("read through NULL:", s->value);
    } else if (MISTAKE == 2) {
        limits[0] = 99;
    } else {
        jump();
    }
    say("nobody gets here\n");
    return 0;
}
