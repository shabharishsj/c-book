#include <stdio.h>

extern long total;
void add(int n);

int main(void)
{
    add(3);
    printf("%ld\n", total);
    return 0;
}
