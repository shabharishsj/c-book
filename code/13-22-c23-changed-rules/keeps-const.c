#include <stdio.h>
#include <string.h>

static void cut(const char *line)
{
    char *equals = strchr(line, '=');   /* BROKEN - do not copy */

    if (equals != nullptr) {
        *equals = '\0';
    }
    printf("%s\n", line);
}

int main(void)
{
    char line[] = "speed=9";

    cut(line);
    return 0;
}
