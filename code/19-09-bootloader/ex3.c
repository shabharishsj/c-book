#include <stdint.h>
#include <stdio.h>

#define NOTE_STAY 0x59415453u

static uint32_t note = 0x7F3A9910;              /* nonsense after switching on */

static void boot(void)
{
    if (note == NOTE_STAY) {
        note = 0;
        printf("update\n");
        return;
    }
    printf("application\n");
}

int main(void)
{
    boot();
    note = NOTE_STAY;                           /* the application asks */
    boot();
    boot();
    boot();
    return 0;
}
