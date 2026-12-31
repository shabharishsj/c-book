#include <stdio.h>
#include "encoder.h"

int main(void)
{
    /* right, right, right, right, left, left, then one is missed */
    const char *const pairs[] = {"00", "10", "11", "01", "00", "01", "11", "00"};
    struct encoder e = {0};

    for (int i = 0; i < 8; i++) {
        encoder_update(&e, pairs[i][0] == '1', pairs[i][1] == '1');
        printf("%s: position %d, errors %d\n", pairs[i], e.position, e.errors);
    }
    return 0;
}
