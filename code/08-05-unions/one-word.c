#include <stdio.h>

struct together {
    int number;
    double value;
    char text[8];
};

union instead {
    int number;
    double value;
    char text[8];
};

int main(void)
{
    printf("struct: %zu bytes\n", sizeof(struct together));
    printf("union:  %zu bytes\n", sizeof(union instead));
    return 0;
}
