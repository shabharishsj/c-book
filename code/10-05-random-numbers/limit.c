#include <stdint.h>
#include <stdio.h>

static uint32_t state = 1;

static int small_rand(void)             /* 0 to 32767 */
{
    state = state * 1103515245u + 12345u;
    return (int)((state >> 16) & 0x7FFFu);
}

int main(void)
{
    int largest = 0;

    for (int i = 0; i < 1000000; i++) {
        int ticket = small_rand() % 100000;

        if (ticket > largest) {
            largest = ticket;
        }
    }
    printf("largest of a million tickets: %d\n", largest);
    return 0;
}
