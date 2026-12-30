#include <stdio.h>

#define WIDTH 10
#define BORDER 2
#define INNER WIDTH - BORDER

int main(void)
{
    enum { DOUBLE_WIDTH = WIDTH * 2 };

    printf("%d\n", INNER);
    printf("%d\n", 3 * INNER);
    printf("%d\n", DOUBLE_WIDTH / 4);
    return 0;
}
