#include <stdio.h>

/* 1. a parameter that is not used needs no name */
static int on_key(int key, int)
{
    return key + 1;
}

/* 2. a grid that is not const fits a parameter with const */
static int first(const int grid[][3])
{
    return grid[0][0];
}

int main(void)
{
    int grid[2][3] = {{7, 8, 9}};

    for (int i = 0; i < 4; i++) {
        if (i % 2 != 0) {
            goto next;
        }
        printf("%d ", i);
next:                           /* 3. a label at the end of a block */
    }

    switch (on_key(1, 0)) {
    case 2:
        int result = first(grid);       /* 4. a declaration behind a label */

        printf("%d\n", result);
        break;
    }
    return 0;
}
