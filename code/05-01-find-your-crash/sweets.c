#include <stdio.h>

int share(int sweets, int children)
{
    return sweets / children;
}

int main(void)
{
    int children = 3;

    while (children >= 0) {
        printf("%d children: %d each\n", children, share(12, children));
        children--;
    }
    return 0;
}
