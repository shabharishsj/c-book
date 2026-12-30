#include <stdio.h>

int main(void)
{
    printf("%c %c %c\n", 'A', '\x41', '\101');
    printf("\x43 is short\n");
    return 0;
}
