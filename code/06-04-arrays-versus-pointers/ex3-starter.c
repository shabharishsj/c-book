#include <stdio.h>

void make_name(char *name)
{
    name = "Ada";
}

int main(void)
{
    char name[10] = "";
    char greeting[] = "Good morning";

    make_name(name);
    printf("%s, %s!\n", greeting, name);
    greeting = "Good evening";
    printf("%s, %c!\n", greeting, name);
    return 0;
}
