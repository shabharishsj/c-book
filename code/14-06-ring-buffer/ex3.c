#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

enum { SIZE = 16 };

static int items[SIZE];
static uint8_t in = 0;
static uint8_t out = 0;

static bool put(int value)
{
    if ((uint8_t)(in - out) == SIZE) {
        return false;
    }
    items[in % SIZE] = value;
    in++;
    return true;
}

static bool take(int *value)
{
    if (in == out) {
        return false;
    }
    *value = items[out % SIZE];
    out++;
    return true;
}

int main(void)
{
    int wrong = 0;
    int next_in = 0;
    int next_out = 0;

    while (put(next_in)) {              /* fill it completely */
        next_in++;
    }
    for (int round = 0; round < 500; round++) {
        for (int k = 0; k < 2; k++) {
            int value = -1;

            if (!take(&value) || value != next_out) {
                wrong++;
            }
            next_out++;
        }
        for (int k = 0; k < 2; k++) {
            if (!put(next_in)) {
                wrong++;
            }
            next_in++;
        }
        if (put(-1)) {                  /* it is full: this must be refused */
            wrong++;
        }
    }
    printf("%d wrong\n", wrong);
    return 0;
}
