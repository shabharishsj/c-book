#include <stdio.h>
#include "join.h"

int main(void)
{
    char text[30] = "";

    if (!join(text, sizeof text, "hello", "there")) {
        return 1;
    }
    printf("%s\n", text);
    return 0;
}
