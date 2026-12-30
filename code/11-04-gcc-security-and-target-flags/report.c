#include <stdio.h>
#include <string.h>

int add_one(int x)
{
    return x + 1;
}

void print_line(int width)
{
    char line[500];

    if (width < 0 || width >= (int)sizeof line) {
        return;
    }
    memset(line, '-', sizeof line);
    line[width] = '\0';
    puts(line);
}
