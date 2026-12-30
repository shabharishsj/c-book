#include <stdint.h>
#include <stdio.h>

int main(void)
{
    /* the first byte says how many follow */
    const uint8_t message[] = {9, 'H', 'i', '!'};
    const uint8_t secret[] = {'p', 'a', 's', 's', 'w', 'd'};
    int beyond = 0;

    for (int i = 1; i <= message[0]; i++) {
        if ((size_t)i >= sizeof message) {
            beyond++;           /* here, the next byte would be somebody else's */
        } else {
            printf("%c", message[i]);
        }
    }
    printf("\n%d bytes of something else would be sent as well\n", beyond);
    (void)secret;
    return 0;
}
