#include <stdio.h>

int main(void)
{
    const char *format = "%d items\n";

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
    printf(format, 3);
#pragma GCC diagnostic pop
    return 0;
}
