#include <stdio.h>

/* Rounds cents to the next 5 cents. Or something like that. */
static int old_round(int cents)
{
    int rest = cents % 5;

    if (rest >= 3) {
        return cents - rest + 5;
    }
    return cents - rest;
}

int main(void)
{
    static const struct {
        int cents;
        int today;
    } cases[] = {
        {0, 0}, {12, 10}, {13, 15}, {100, 100}, {-12, -10},
        {-13, -10},                     /* strange: 13 becomes 15. See the text */
    };
    int different = 0;

    for (int i = 0; i < 6; i++) {
        int result = old_round(cases[i].cents);

        if (result != cases[i].today) {
            different++;
            printf("%d: %d, expected %d\n", cases[i].cents, result, cases[i].today);
        }
    }
    printf("6 cases, %d different\n", different);
    return different == 0 ? 0 : 1;
}
