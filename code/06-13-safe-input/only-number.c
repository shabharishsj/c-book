#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    const char *input = "1.500";    /* somebody means one thousand five hundred */
    long amount = strtol(input, NULL, 10);

    printf("Paying %ld\n", amount);
    return 0;
}
