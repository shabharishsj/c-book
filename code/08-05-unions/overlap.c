#include <stdio.h>

union value {
    int number;
    char text[8];
};

int main(void)
{
    union value v = {.number = 0};

    printf("%p %p %p\n", (void *)&v, (void *)&v.number, (void *)v.text);
    v.number = 1819043144;
    printf("%d\n", v.number);
    printf("%.4s\n", v.text);
    v.text[0] = 'J';
    printf("%d\n", v.number);
    return 0;
}
