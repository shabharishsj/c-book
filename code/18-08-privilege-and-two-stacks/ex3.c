#include <stdint.h>
#include <stdio.h>

/* movs r0, #5 / svc 2 / movs r0, #7 / svc 200 / nop */
static const uint8_t code[] = {0x05, 0x20, 0x02, 0xDF, 0x07, 0x20, 0xC8, 0xDF, 0x00, 0xBF};

/* place: where the program goes on after the svc. */
static int number_of(unsigned int place)
{
    if (place < 2 || place > sizeof code || code[place - 1] != 0xDF) {
        return -1;
    }
    return code[place - 2];
}

int main(void)
{
    printf("%d\n", number_of(4));
    printf("%d\n", number_of(8));
    printf("%d\n", number_of(2));
    printf("%d\n", number_of(0));
    return 0;
}
