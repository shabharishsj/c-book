#include <stdio.h>
#include "say.h"

int main(void)
{
    char line[40];

    snprintf(line, sizeof line, "temperature %d\n", 21);
    say(line);
    return 0;
}
