#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct person {
    char *name;
    int age;
};

int main(void)
{
    struct person a = {malloc(10), 36};

    if (a.name == NULL) {
        return 1;
    }
    strcpy(a.name, "Ada");

    struct person b = a;

    b.age = 5;
    strcpy(b.name, "Bob");
    printf("%s %d\n", a.name, a.age);
    printf("%s %d\n", b.name, b.age);
    free(a.name);
    return 0;
}
