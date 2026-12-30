#include <stdio.h>

int main(void)
{
    int edi = 6;
    int esi = 4;
    int eax = 0;

loop:
    eax += edi;
    esi -= 1;
    if (esi != 0) {
        goto loop;
    }
    printf("%d\n", eax);
    return 0;
}
