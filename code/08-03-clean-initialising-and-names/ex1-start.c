#include <stdio.h>

struct colour {
    int red;
    int green;
    int blue;
};

int main(void)
{
    struct colour c = {.blue = 9, .red = 1};
    int steps[6] = {[4] = 7, [1] = 3};

    printf("%d %d %d\n", c.red, c.green, c.blue);
    c = (struct colour){.green = 5};
    printf("%d %d %d\n", c.red, c.green, c.blue);
    for (int i = 0; i < 6; i++) {
        printf("%d ", steps[i]);
    }
    printf("\n");
    return 0;
}
