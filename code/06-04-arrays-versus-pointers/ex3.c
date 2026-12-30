#include <stdio.h>

void make_name(char *name)
{
    name[0] = 'A';
    name[1] = 'd';
    name[2] = 'a';
    name[3] = '\0';
}

int main(void)
{
    char name[10] = "";
    const char *greeting = "Good morning";

    make_name(name);
    printf("%s, %s!\n", greeting, name);
    greeting = "Good evening";
    printf("%s, %s!\n", greeting, name);
    return 0;
}
