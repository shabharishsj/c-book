#include <stddef.h>
#include <stdio.h>

static int price(unsigned int size)
{
    switch (size) {
    case 0: return 5;
    case 1: return 9;
    case 2: return 14;
    }
    unreachable();
}

int main(int argc, char **)
{
    printf("%d\n", price((unsigned int)argc + 6));
    return 0;
}
