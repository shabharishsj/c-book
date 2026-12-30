#include <stdio.h>

int main(void)
{
    char city[] = "Rome";
    char name[20] = "Anna";
    char empty[20] = "";

    printf("%zu bytes for %s\n", sizeof city, city);
    printf("%zu bytes for %s\n", sizeof name, name);
    printf("%zu bytes for [%s]\n", sizeof empty, empty);

    city[0] = 'H';
    printf("%s, first letter %c\n", city, city[0]);
    return 0;
}
