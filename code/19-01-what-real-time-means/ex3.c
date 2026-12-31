#include <stdbool.h>
#include <stdio.h>

enum { ROWS = 6 };

static void check_valve(void)
{
    printf("valve\n");
}

/* Draws one row. Returns true when the whole picture is finished. */
static bool draw(void)
{
    static int row = 0;

    printf("  row %d\n", row);
    row++;
    if (row == ROWS) {
        row = 0;
        return true;
    }
    return false;
}

int main(void)
{
    for (int picture = 0; picture < 2; picture++) {
        bool finished = false;

        while (!finished) {
            check_valve();
            finished = draw();
        }
        printf("picture %d finished\n", picture);
    }
    return 0;
}
