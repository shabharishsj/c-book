#include <stdio.h>

int main(void)
{
    int heights[4] = {170, 182, 165, 178};
    int tallest = 0;

    for (int i = 1; i < 4; i++) {
        if (heights[i] > tallest) {
            tallest = i;
        }
    }
    printf("The tallest person has number %d.\n", tallest);
    return 0;
}
