#include <stdbool.h>
#include <stdio.h>

/* old: g is the weight in grams, a: abroad, e: express */
static int ship(int g, int a, int e)
{
    int c = -1;
    if (g > 0) {
        if (g <= 31500) {
            if (g <= 2000) {
                c = 450;
            } else {
                if (g <= 10000) {
                    c = 850;
                } else {
                    c = 1650;
                }
            }
            if (a) {
                c = c * 2;
            }
            if (e) {
                c = c + 1000;
            }
        }
    }
    return c;
}

#define MAX_GRAMS        31500
#define SMALL_GRAMS       2000
#define MEDIUM_GRAMS     10000
#define EXPRESS_CENTS     1000
#define NOT_POSSIBLE      (-1)

/* The price without extras. */
static int basic_cents(int grams)
{
    if (grams <= SMALL_GRAMS) {
        return 450;
    }
    if (grams <= MEDIUM_GRAMS) {
        return 850;
    }
    return 1650;
}

/* NOT_POSSIBLE if the weight is not from 1 to MAX_GRAMS. */
static int shipping_cents(int grams, bool is_abroad, bool is_express)
{
    if (grams <= 0 || grams > MAX_GRAMS) {
        return NOT_POSSIBLE;
    }

    int cents = basic_cents(grams);

    if (is_abroad) {
        cents *= 2;
    }
    if (is_express) {
        cents += EXPRESS_CENTS;         /* not doubled abroad */
    }
    return cents;
}

int main(void)
{
    int compared = 0;
    int different = 0;

    for (int grams = 0; grams <= 40000; grams++) {
        for (int extras = 0; extras < 4; extras++) {
            bool is_abroad = (extras & 1) != 0;
            bool is_express = (extras & 2) != 0;

            compared++;
            if (ship(grams, is_abroad, is_express)
                != shipping_cents(grams, is_abroad, is_express)) {
                different++;
            }
        }
    }
    printf("%d compared, %d different\n", compared, different);
    return different == 0 ? 0 : 1;
}
