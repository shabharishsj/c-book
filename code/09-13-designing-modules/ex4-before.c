#include <stdio.h>

int main(void)
{
    char names[20][32];
    int cents[20];
    int pieces[20];
    int n = 0;
    long total = 0;

    while (n < 20 && scanf("%31s %d %d", names[n], &cents[n], &pieces[n]) == 3) {
        n++;
    }
    for (int i = 0; i < n; i++) {
        long price = (long)cents[i] * pieces[i];

        if (pieces[i] >= 10) {
            price = price * 90 / 100;
        }
        printf("%-10s %3d %8ld.%02ld\n", names[i], pieces[i], price / 100, price % 100);
        total += price;
    }
    printf("%-14s %8ld.%02ld\n", "total", total / 100, total % 100);
    return 0;
}
