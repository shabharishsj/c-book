#include <stdio.h>

enum { SIZE = 4, NONE = 2 };

static int blocks[2][SIZE];
static int full = NONE;

static void sample(int value)
{
    static int filling;
    static int count;

    blocks[filling][count] = value;
    count++;
    if (count == SIZE) {
        count = 0;
        full = filling;
        filling = 1 - filling;
    }
}

int main(void)
{
    for (int value = 1; value <= 12; value++) {
        sample(value);
        if (full != NONE) {
            int sum = 0;

            for (int i = 0; i < SIZE; i++) {
                sum += blocks[full][i];
            }
            full = NONE;
            printf("%d\n", sum);
        }
    }
    return 0;
}
