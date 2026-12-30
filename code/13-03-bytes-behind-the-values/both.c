#include <stdbool.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    unsigned char seven = 7;
    bool ready = false;

    memcpy(&ready, &seven, 1);          /* put the byte 7 into the bool */
    if (ready) {
        printf("it is true\n");
    }
    if (!ready) {
        printf("it is false\n");
    }
    return 0;
}
