#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { ROUNDS = 600000 };

static int random_below(int n)
{
    unsigned total = (unsigned)RAND_MAX + 1u;
    unsigned usable = total / (unsigned)n * (unsigned)n;
    unsigned r = 0;

    do {
        r = (unsigned)rand();
    } while (r >= usable);
    return (int)(r % (unsigned)n);
}

static void swap(char *a, char *b)
{
    char old = *a;

    *a = *b;
    *b = old;
}

static void shuffle(char *cards, int n)
{
    for (int i = n - 1; i > 0; i--) {
        swap(&cards[i], &cards[random_below(i + 1)]);
    }
}

static void naive_shuffle(char *cards, int n)
{
    for (int i = 0; i < n; i++) {
        swap(&cards[i], &cards[random_below(n)]);
    }
}

int main(void)
{
    const char *const orders[] = {"ABC", "ACB", "BAC", "BCA", "CAB", "CBA"};
    int right[6] = {0};
    int naive[6] = {0};

    srand(1);
    for (int i = 0; i < ROUNDS; i++) {
        char a[] = "ABC";
        char b[] = "ABC";

        shuffle(a, 3);
        naive_shuffle(b, 3);
        for (int k = 0; k < 6; k++) {
            right[k] += strcmp(a, orders[k]) == 0;
            naive[k] += strcmp(b, orders[k]) == 0;
        }
    }
    printf("order  right  naive\n");
    for (int k = 0; k < 6; k++) {
        printf("%-5s %5.1f%% %5.1f%%\n", orders[k],
               100.0 * right[k] / ROUNDS, 100.0 * naive[k] / ROUNDS);
    }
    return 0;
}
