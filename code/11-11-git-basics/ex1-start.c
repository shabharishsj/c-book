#include <stdio.h>
#include <string.h>

static void status(const char *commit, const char *staged, const char *working)
{
    char first = strcmp(commit, staged) == 0 ? ' ' : 'M';
    char second = strcmp(staged, working) == 0 ? ' ' : 'M';

    printf("[%c%c]\n", first, second);
}

int main(void)
{
    status("int x;", "int x;", "int y;");
    status("int x;", "int y;", "int y;");
    status("int x;", "int y;", "int z;");
    return 0;
}
