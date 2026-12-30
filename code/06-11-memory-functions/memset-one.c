#include <stdio.h>
#include <string.h>

int main(void)
{
    int counters[4];

    memset(counters, 1, sizeof counters);
    printf("%d\n", counters[0]);
    printf("%x\n", (unsigned int)counters[0]);
    return 0;
}
