#include <stdio.h>

struct item {
    const char *name;
    int count;
    int cents;
};

int main(void)
{
    const struct item list[] = {
        {"bread", 2, 250},
        {"cheese", 1, 430},
        {"eggs", 6, 35}
    };
    int total = 0;

    for (size_t i = 0; i < sizeof list / sizeof list[0]; i++) {
        int price = list[i].count * list[i].cents;

        printf("%d x %-8s%5d\n", list[i].count, list[i].name, price);
        total += price;
    }
    printf("total       %5d\n", total);
    return 0;
}
