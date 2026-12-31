#include <stdio.h>

enum { TIME = 1000, HANDLER = 20, WORK = 30 };         /* microseconds */

int main(void)
{
    for (int arriving = 10; arriving <= 50; arriving += 10) {
        int left = TIME - arriving * HANDLER;           /* handlers come first */
        int possible = left / WORK;

        printf("%d arrive per millisecond, %d passed on\n", arriving,
               possible < arriving ? possible : arriving);
    }
    return 0;
}
