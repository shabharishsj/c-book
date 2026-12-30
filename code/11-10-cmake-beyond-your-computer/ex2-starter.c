#include <ctype.h>
#include <stdio.h>

/* Prints both possible files for one prefix. */
static void show_places(const char *prefix, const char *name)
{
    /* your code here */
}

int main(void)
{
    const char *prefixes[] = {"/home/ada/out", "/usr/local"};

    for (int i = 0; i < 2; i++) {
        show_places(prefixes[i], "Units");
    }
    return 0;
}
