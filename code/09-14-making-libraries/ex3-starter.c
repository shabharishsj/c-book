#include <stdio.h>
#include "ex3-counter-starter.h"

int main(void)
{
    init(3);
    add();
    add();
    add();
    printf("%d\n", value);
    add();
    return 0;
}
