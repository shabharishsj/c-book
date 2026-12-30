#include <stdio.h>

#include "beep.h"

int main(void)
{
    for (int i = 0; i < BEEP_COUNT; i++) {
        printf("beep ");
    }
    printf("\n");
    return 0;
}
