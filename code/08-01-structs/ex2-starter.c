#include <stdio.h>

struct item {
    const char *name;
    /* two members are missing here */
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
        /* your code here */
    }
    printf("total       %5d\n", total);
    return 0;
}
