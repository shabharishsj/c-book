#include <ctype.h>
#include <stdio.h>

/* Prints both possible files for one prefix. */
static void show_places(const char *prefix, const char *name)
{
    printf("%s/lib/cmake/%s/%sConfig.cmake\n", prefix, name, name);
    printf("%s/lib/cmake/%s/", prefix, name);
    for (const char *p = name; *p != '\0'; p++) {
        putchar(tolower((unsigned char)*p));
    }
    printf("-config.cmake\n");
}

int main(void)
{
    const char *prefixes[] = {"/home/ada/out", "/usr/local"};

    for (int i = 0; i < 2; i++) {
        show_places(prefixes[i], "Units");
    }
    return 0;
}
