#include <stdio.h>

struct node {
    const char *text;
    const int *numbers;
    int count;
};

static const struct node table[] = {
    {"primes", (const int[]){2, 3, 5, 7}, 4},
    {"squares", (const int[]){1, 4, 9}, 3}
};

int main(void)
{
    for (size_t i = 0; i < sizeof table / sizeof table[0]; i++) {
        printf("%-8s", table[i].text);
        for (int k = 0; k < table[i].count; k++) {
            printf(" %d", table[i].numbers[k]);
        }
        printf("\n");
    }
    return 0;
}
