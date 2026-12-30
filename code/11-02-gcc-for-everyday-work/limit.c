#include <stdio.h>

#ifndef LIMIT
#define LIMIT 20
#endif

#ifndef PLACE
#define PLACE "living room"
#endif

int main(void)
{
    printf("%s: at most %d degrees\n", PLACE, LIMIT);
    return 0;
}
