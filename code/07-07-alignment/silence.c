#include <stdio.h>
#include <string.h>

int main(void)
{
    char line[] = "xABCD";
    void *p = line + 1;
    int *n = p;

    printf("%d\n", *n == 0x44434241);
    return 0;
}
