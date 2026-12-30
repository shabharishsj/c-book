#include <stdio.h>

static const int table[4] = {10, 20, 30, 40};

int known(int number)
{
    for (int i = 0; i <= 4; i++) {
        if (table[i] == number) {
            return 1;
        }
    }
    return 0;
}

int main(void)
{
    printf("30: %s\n", known(30) ? "open" : "closed");
    printf("77: %s\n", known(77) ? "open" : "closed");
    return 0;
}
