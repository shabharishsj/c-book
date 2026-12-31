/* On the PC: switches the power off at every possible moment of an update.
   (To keep it short, bytes can be written here without erasing.) */
#include <stdio.h>
#include <string.h>

enum { SIZE = 32 };                             /* bytes of a program */

struct place {
    unsigned char program[SIZE];
    unsigned char sum;                          /* plays the CRC */
    unsigned char valid;                        /* plays the magic number: 1 */
};

static int power;                               /* so many writes are still possible */

static void write_byte(unsigned char *place, unsigned char value)
{
    if (power > 0) {
        *place = value;
        power--;
    }
}

static unsigned char sum_of(const struct place *p)
{
    unsigned char sum = 0;

    for (int i = 0; i < SIZE; i++) {
        sum = (unsigned char)(sum + p->program[i]);
    }
    return sum;
}

static int is_good(const struct place *p)
{
    return p->valid == 1 && p->sum == sum_of(p);
}

static void update(struct place *to, const struct place *new_one)
{
    write_byte(&to->valid, 0xFF);               /* first: no longer valid */
    for (int i = 0; i < SIZE; i++) {
        write_byte(&to->program[i], new_one->program[i]);
    }
    write_byte(&to->sum, new_one->sum);
    write_byte(&to->valid, 1);                  /* last of all: valid */
}

/* Tries all moments. Returns how many times the device was left without a program. */
static int broken_devices(int places)
{
    int broken = 0;

    for (int moment = 0; moment <= SIZE + 3; moment++) {
        struct place old = {.program = "the old program, it works", .valid = 1};
        struct place new_one = {.program = "the new program, much better", .valid = 1};
        struct place flash[2] = {0};

        old.sum = sum_of(&old);
        new_one.sum = sum_of(&new_one);
        flash[0] = old;
        power = moment;
        update(&flash[places - 1], &new_one);   /* with one place: over itself */
        broken += !is_good(&flash[0]) && !is_good(&flash[1]);
    }
    return broken;
}

int main(void)
{
    printf("one place:  %d of %d devices are broken\n", broken_devices(1), SIZE + 4);
    printf("two places: %d of %d devices are broken\n", broken_devices(2), SIZE + 4);
    return 0;
}
