#include <stdio.h>

struct small {
    unsigned int a : 3;
    unsigned int b : 5;
};

int main(void)
{
    struct small s = {.a = 3, .b = 3};

    s.a++;
    s.b++;
    printf("%d %d\n", s.a, s.b);
    s.b = s.b * 5;
    printf("%d\n", s.b);
    return 0;
}
