#include <stdio.h>

int main(void)
{
    char line[32] = "abc";

    snprintf(line, sizeof line, "%s-%s", line, "def");
    printf("done\n");
    return line[0] == 'x';    /* only so that line is used */
}
