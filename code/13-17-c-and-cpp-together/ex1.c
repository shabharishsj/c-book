#include <stdio.h>

int main(void)
{
    char letter = 'x';

    printf("%zu %zu\n", sizeof letter, sizeof ((char)'x'));
    return 0;
}
