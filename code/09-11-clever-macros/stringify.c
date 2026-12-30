#include <stdio.h>

#define SHOW(expression) printf("%s = %d\n", #expression, (expression))

int main(void)
{
    int apples = 7;

    SHOW(apples);
    SHOW(apples * 2 + 1);
    SHOW((int)sizeof(int));
    return 0;
}
