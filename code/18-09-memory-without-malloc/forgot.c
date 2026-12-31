#include "no-heap.h"

int main(void)
{
    char *buffer = malloc(100);

    return buffer == 0;
}
