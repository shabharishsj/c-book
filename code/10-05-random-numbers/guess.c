#include <stdio.h>
#include <stdlib.h>

static int next_code(void)
{
    return rand() % 1000000;
}

int main(void)
{
    /* the shop, started at some secret second */
    srand(1798612345u);

    int my_voucher = next_code();
    int your_voucher = next_code();

    /* the attacker knows only my_voucher, and the hour */
    unsigned hour = 1798610400u;

    for (unsigned seed = hour; seed < hour + 3600u; seed++) {
        srand(seed);
        if (next_code() == my_voucher) {
            printf("the shop started at second %u\n", seed - hour);
            printf("the next voucher is  %06d\n", next_code());
        }
    }
    printf("the shop really sent %06d\n", your_voucher);
    return 0;
}
